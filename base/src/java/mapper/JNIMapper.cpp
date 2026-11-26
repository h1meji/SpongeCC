#include "JNIMapper.h"

#include <string_view>

#include "util/logger.h"
#include "util/strings.h"
#include "java/java.h"

JNIMapper::JNIMapper(const uint8_t *data, size_t length, JNIEnv *env, jvmtiEnv *tiEnv, JavaVM *vm) : env(env), tiEnv(tiEnv), vm(vm)
{
  if (!env)
  {
    LOG_ERROR("JNI environment is null - cannot initialize JNIMapper");
    return;
  }

  // Turn "data" into nlohmann::json.
  try
  {
    std::string jsonStr(reinterpret_cast<const char *>(data), length);
    mappings = nlohmann::json::parse(jsonStr);
    LOG_INFO("Loaded %d mappings from JSON data", mappings.size() - 1);

    // Resolve everything that is already loaded up front, the rest gets cached once the game loads it.
    for (auto &[key, value] : mappings.items())
    {
      jclass clazz = GetClass(key);
      if (!clazz)
        continue;

      LOG_DEBUG("Added '%s' to the class map. (%p)", key.c_str(), clazz);

      if (mappings[key].contains("fields"))
      {
        for (auto &[fKey, fValue] : mappings[key]["fields"].items())
          GetFieldID(key, fKey);
      }

      if (mappings[key].contains("methods"))
      {
        for (auto &[mKey, mValue] : mappings[key]["methods"].items())
          GetMethodID(key, mKey);
      }
    }
  }
  catch (const std::exception &e)
  {
    std::cerr << e.what() << '\n';
  }
}

void JNIMapper::Shutdown()
{
  std::lock_guard lock(cacheMutex);

  for (auto &[key, value] : classes)
  {
    if (value)
      Env()->DeleteGlobalRef(value);
  }
  classes.clear();
  fields.clear();
  methods.clear();
}

std::vector<MappedMethod> JNIMapper::GetMappedMethods() const
{
  std::vector<MappedMethod> result;

  for (auto &[key, value] : mappings.items())
  {
    if (!value.is_object() || !value.contains("name") || !value.contains("methods"))
      continue;

    for (auto &[mKey, mValue] : value["methods"].items())
    {
      DecodedSig decodedSig(mValue.get<std::string>());
      result.push_back({key + "." + mKey, value["name"].get<std::string>(), decodedSig.name, decodedSig.sig});
    }
  }

  return result;
}

jclass JNIMapper::GetClass(const std::string &className, bool useMappings)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get class - class name is empty");
    return nullptr;
  }

  std::lock_guard lock(cacheMutex);

  // Check if the class is already cached (most likely is)
  auto cached = classes.find(className);
  if (cached != classes.end())
  {
    return cached->second;
  }

  auto now = std::chrono::steady_clock::now();
  auto miss = classMisses.find(className);
  bool missedBefore = miss != classMisses.end();
  if (missedBefore && now - miss->second < ClassRetryInterval)
  {
    return nullptr;
  }

  if (!env)
  {
    LOG_ERROR("Cannot get class '%s' - JNI environment is null", className.c_str());
    return nullptr;
  }

  // Remember the attempt, also when the mappings are broken so the warnings below aren't logged every call.
  classMisses[className] = now;

  std::string classPath;
  if (useMappings)
  {
    // Get the class "path" from the mappings.
    if (!mappings.contains(className))
    {
      if (!missedBefore)
        LOG_WARNING("Class '%s' not found in mappings", className.c_str());
      return nullptr;
    }

    if (!mappings[className].contains("name"))
    {
      if (!missedBefore)
        LOG_WARNING("Missing 'name' field for class '%s'", className.c_str());
      return nullptr;
    }
    classPath = mappings[className]["name"].get<std::string>();
  }
  else
  {
    classPath = className;
  }

  jclass localClass = Sponge::Java::GetClass(classPath);
  if (!localClass)
  {
    if (!missedBefore)
      LOG_DEBUG("Class '%s' is not loaded yet, retrying every %llds", className.c_str(), static_cast<long long>(ClassRetryInterval.count()));
    return nullptr;
  }

  jclass globalClass = static_cast<jclass>(Env()->NewGlobalRef(localClass));
  Env()->DeleteLocalRef(localClass);

  classes[className] = globalClass;
  classMisses.erase(className);

  if (missedBefore)
    LOG_DEBUG("Class '%s' got loaded, added it to the class map. (%p)", className.c_str(), globalClass);

  return globalClass;
}

CFieldID JNIMapper::GetFieldID(const std::string &className, const std::string &fieldName)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get field Id - class name is empty");
    return CFieldID();
  }

  if (fieldName.empty())
  {
    LOG_ERROR("Cannot get field Id - field name is empty");
    return CFieldID();
  }

  std::lock_guard lock(cacheMutex);

  // Check if the field is already cached (most likely is)
  std::string fullName = className + ":" + fieldName;
  auto cached = fields.find(fullName);
  if (cached != fields.end())
  {
    return cached->second;
  }

  if (fieldMisses.contains(fullName))
  {
    return CFieldID();
  }

  if (!env)
  {
    LOG_ERROR("Cannot get field id '%s' of '%s' - JNI environment is null", fieldName.c_str(), className.c_str());
    return CFieldID();
  }

  // Not loaded yet, try again once it is (GetClass limits how often it looks)
  jclass clazz = GetClass(className);
  if (!clazz)
  {
    return CFieldID();
  }

  // Get the field from the mappings.
  if (!mappings.contains(className))
  {
    LOG_WARNING("Class '%s' not found in mappings", className.c_str());
    fieldMisses.insert(fullName);
    return CFieldID();
  }

  if (!mappings[className].contains("fields"))
  {
    LOG_WARNING("Class '%s' not setup correctly in mappings, 'fields' missing", className.c_str());
    fieldMisses.insert(fullName);
    return CFieldID();
  }

  if (!mappings[className]["fields"].contains(fieldName))
  {
    LOG_WARNING("Field '%s' not found in class '%s' in mappings", fieldName.c_str(), className.c_str());
    fieldMisses.insert(fullName);
    return CFieldID();
  }

  DecodedSig decodedSig = DecodedSig(mappings[className]["fields"][fieldName].get<std::string>());

  jfieldID fieldId;
  if (decodedSig.isStatic)
  {
    fieldId = Env()->GetStaticFieldID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }
  else
  {
    fieldId = Env()->GetFieldID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }

  if (!fieldId)
  {
    // GetFieldID leaves a NoSuchFieldError pending, which breaks every JNI call after it
    if (Env()->ExceptionCheck())
      Env()->ExceptionClear();

    LOG_ERROR("Failed to get field ID '%s' from the class '%s'", fieldName.c_str(), className.c_str());
    fieldMisses.insert(fullName);
    return CFieldID();
  }

  CFieldID result(fieldId, decodedSig.isStatic, clazz);
  fields[fullName] = result;
  return result;
}

CMethodID JNIMapper::GetMethodID(const std::string &className, const std::string &methodName)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get method Id - class name is empty");
    return CMethodID();
  }

  if (methodName.empty())
  {
    LOG_ERROR("Cannot get method Id - method name is empty");
    return CMethodID();
  }

  std::lock_guard lock(cacheMutex);

  // Check if the method is already cached (most likely is)
  std::string fullName = className + ":" + methodName;
  auto cached = methods.find(fullName);
  if (cached != methods.end())
  {
    return cached->second;
  }

  if (methodMisses.contains(fullName))
  {
    return CMethodID();
  }

  if (!env)
  {
    LOG_ERROR("Cannot get method id '%s' of '%s' - JNI environment is null", methodName.c_str(), className.c_str());
    return CMethodID();
  }

  // Not loaded yet, try again once it is (GetClass limits how often it looks)
  jclass clazz = GetClass(className);
  if (!clazz)
  {
    return CMethodID();
  }

  // Get the method from the mappings.
  if (!mappings.contains(className))
  {
    LOG_WARNING("Class '%s' not found in mappings", className.c_str());
    methodMisses.insert(fullName);
    return CMethodID();
  }

  if (!mappings[className].contains("methods"))
  {
    LOG_WARNING("Class '%s' not setup correctly in mappings, 'methods' missing", className.c_str());
    methodMisses.insert(fullName);
    return CMethodID();
  }

  if (!mappings[className]["methods"].contains(methodName))
  {
    LOG_WARNING("Method '%s' not found in class '%s' in mappings", methodName.c_str(), className.c_str());
    methodMisses.insert(fullName);
    return CMethodID();
  }

  DecodedSig decodedSig = DecodedSig(mappings[className]["methods"][methodName].get<std::string>());

  jmethodID methodId;
  if (decodedSig.isStatic)
  {
    methodId = Env()->GetStaticMethodID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }
  else
  {
    methodId = Env()->GetMethodID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }

  if (!methodId)
  {
    // GetMethodID leaves a NoSuchMethodError pending, which breaks every JNI call after it
    if (Env()->ExceptionCheck())
      Env()->ExceptionClear();

    LOG_ERROR("Failed to get method ID '%s' from the class '%s'", methodName.c_str(), className.c_str());
    methodMisses.insert(fullName);
    return CMethodID();
  }

  CMethodID result(methodId, decodedSig.isStatic, clazz);
  methods[fullName] = result;
  return result;
}

std::string JNIMapper::GetClassPath(const std::string &className)
{
  if (!mappings.contains(className) || !mappings[className].contains("name"))
    return "";

  return mappings[className]["name"].get<std::string>();
}

std::string JNIMapper::GetMethodName(const std::string &className, const std::string &methodName)
{
  if (!mappings.contains(className) || !mappings[className].contains("methods") || !mappings[className]["methods"].contains(methodName))
    return "";

  return DecodedSig(mappings[className]["methods"][methodName].get<std::string>()).name;
}

std::string JNIMapper::GetMethodDescriptor(const std::string &className, const std::string &methodName)
{
  if (!mappings.contains(className) || !mappings[className].contains("methods") || !mappings[className]["methods"].contains(methodName))
    return "";

  return DecodedSig(mappings[className]["methods"][methodName].get<std::string>()).sig;
}

// Encoded format: "S|<signature>|<name>" for static members, anything else in the first field for instance members
DecodedSig::DecodedSig(std::string encoded)
{
  std::string_view rest(encoded);
  std::string_view parts[3];

  for (std::string_view &part : parts)
  {
    size_t bar = rest.find('|');
    part = rest.substr(0, bar);
    rest = bar == std::string_view::npos ? std::string_view{} : rest.substr(bar + 1);
  }

  this->isStatic = parts[0] == "S";
  this->sig = std::string(parts[1]);
  this->name = std::string(parts[2]);

  if (this->sig.empty() || this->name.empty())
    LOG_WARNING("Malformed mapping signature: \"%s\"", encoded.c_str());
}
