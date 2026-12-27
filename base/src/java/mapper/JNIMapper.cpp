#include "JNIMapper.h"

#include <string_view>
#include <vector>

#include "util/logger.h"
#include "java/java.h"

JNIMapper::JNIMapper(const uint8_t *data, size_t length, JNIEnv *env, jvmtiEnv *tiEnv, JavaVM *vm) : env(env), tiEnv(tiEnv), vm(vm)
{
  if (!env)
  {
    LOG_ERROR("JNI environment is null - cannot initialize JNIMapper");
    return;
  }

  // Turn "data" into plain structs, going through json on every lookup is slow.
  try
  {
    std::string jsonStr(reinterpret_cast<const char *>(data), length);
    LoadMappings(nlohmann::json::parse(jsonStr));
    LOG_INFO("Loaded %d mappings from JSON data", (int)mappings.size());

    // Resolve everything that is already loaded up front, the rest gets cached once the game loads it.
    for (auto &[key, mapped] : mappings)
    {
      jclass clazz = GetClass(key);
      if (!clazz)
      {
        LOG_DEBUG("Class '%s' is not loaded yet", key.c_str());
        continue;
      }

      for (auto &[fKey, fValue] : mapped.fields)
        FindField(key, fKey);

      for (auto &[mKey, mValue] : mapped.methods)
        FindMethod(key, mKey);
    }
  }
  catch (const std::exception &e)
  {
    std::cerr << e.what() << '\n';
  }
}

void JNIMapper::LoadMappings(const nlohmann::json &json)
{
  for (auto &[key, value] : json.items())
  {
    if (!value.is_object())
      continue;

    if (!value.contains("name"))
    {
      LOG_WARNING("Missing 'name' field for class '%s'", key.c_str());
      continue;
    }

    MappedClass mapped;
    mapped.path = value["name"].get<std::string>();

    if (value.contains("fields"))
    {
      for (auto &[fKey, fValue] : value["fields"].items())
        mapped.fields.emplace(fKey, DecodedSig(fValue.get<std::string>()));
    }

    if (value.contains("methods"))
    {
      for (auto &[mKey, mValue] : value["methods"].items())
        mapped.methods.emplace(mKey, DecodedSig(mValue.get<std::string>()));
    }

    mappings.emplace(key, std::move(mapped));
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

  for (auto &[key, mapped] : mappings)
  {
    for (auto &[mKey, method] : mapped.methods)
      result.push_back({key + "." + mKey, mapped.path, method.name, method.sig});
  }

  return result;
}

jclass JNIMapper::GetClass(const std::string &className)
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

  if (!mappings.contains(className))
  {
    if (unknownClasses.insert(className).second)
      LOG_WARNING("Class '%s' not found in mappings", className.c_str());
    return nullptr;
  }

  if (!classRetry.Begin())
  {
    return nullptr;
  }

  ResolveClasses();

  cached = classes.find(className);
  return cached != classes.end() ? cached->second : nullptr;
}

// Looks up every mapped class that isn't cached yet in one go. Must be called with cacheMutex held.
void JNIMapper::ResolveClasses()
{
  std::map<std::string, jclass, std::less<>> found;
  for (auto &[key, mapped] : mappings)
  {
    if (!classes.contains(key))
      found.emplace(mapped.path, nullptr);
  }

  Sponge::Java::FindClasses(found);

  for (auto &[key, mapped] : mappings)
  {
    if (classes.contains(key))
      continue;

    jclass localClass = found[mapped.path];
    if (!localClass)
      continue;

    jclass globalClass = static_cast<jclass>(Env()->NewGlobalRef(localClass));
    classes[key] = globalClass;
    LOG_DEBUG("Added '%s' to the class map. (%p)", key.c_str(), globalClass);
  }

  for (auto &[path, localClass] : found)
  {
    if (localClass)
      Env()->DeleteLocalRef(localClass);
  }
}

const CFieldID *JNIMapper::FindField(const std::string &className, const std::string &fieldName)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get field Id - class name is empty");
    return nullptr;
  }

  if (fieldName.empty())
  {
    LOG_ERROR("Cannot get field Id - field name is empty");
    return nullptr;
  }

  std::lock_guard lock(cacheMutex);

  // Check if the field is already cached (most likely is)
  std::string fullName = className + ":" + fieldName;
  auto cached = fields.find(fullName);
  if (cached != fields.end())
  {
    return &cached->second;
  }

  if (fieldMisses.contains(fullName))
  {
    return nullptr;
  }

  if (!env)
  {
    LOG_ERROR("Cannot get field id '%s' of '%s' - JNI environment is null", fieldName.c_str(), className.c_str());
    return nullptr;
  }

  // Not loaded yet, try again once it is (GetClass limits how often it looks)
  jclass clazz = GetClass(className);
  if (!clazz)
  {
    return nullptr;
  }

  // Get the field from the mappings.
  const MappedClass &mapped = mappings.at(className);
  auto mappedField = mapped.fields.find(fieldName);
  if (mappedField == mapped.fields.end())
  {
    LOG_WARNING("Field '%s' not found in class '%s' in mappings", fieldName.c_str(), className.c_str());
    fieldMisses.insert(fullName);
    return nullptr;
  }

  const DecodedSig &decodedSig = mappedField->second;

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
    return nullptr;
  }

  return &fields.emplace(fullName, CFieldID(fieldId, decodedSig.isStatic, clazz)).first->second;
}

CFieldID JNIMapper::GetFieldID(const std::string &className, const std::string &fieldName)
{
  const CFieldID *id = FindField(className, fieldName);
  return id ? *id : CFieldID();
}

const CMethodID *JNIMapper::FindMethod(const std::string &className, const std::string &methodName)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get method Id - class name is empty");
    return nullptr;
  }

  if (methodName.empty())
  {
    LOG_ERROR("Cannot get method Id - method name is empty");
    return nullptr;
  }

  std::lock_guard lock(cacheMutex);

  // Check if the method is already cached (most likely is)
  std::string fullName = className + ":" + methodName;
  auto cached = methods.find(fullName);
  if (cached != methods.end())
  {
    return &cached->second;
  }

  if (methodMisses.contains(fullName))
  {
    return nullptr;
  }

  if (!env)
  {
    LOG_ERROR("Cannot get method id '%s' of '%s' - JNI environment is null", methodName.c_str(), className.c_str());
    return nullptr;
  }

  // Not loaded yet, try again once it is (GetClass limits how often it looks)
  jclass clazz = GetClass(className);
  if (!clazz)
  {
    return nullptr;
  }

  // Get the method from the mappings.
  const MappedClass &mapped = mappings.at(className);
  auto mappedMethod = mapped.methods.find(methodName);
  if (mappedMethod == mapped.methods.end())
  {
    LOG_WARNING("Method '%s' not found in class '%s' in mappings", methodName.c_str(), className.c_str());
    methodMisses.insert(fullName);
    return nullptr;
  }

  const DecodedSig &decodedSig = mappedMethod->second;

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
    return nullptr;
  }

  return &methods.emplace(fullName, CMethodID(methodId, decodedSig.isStatic, clazz)).first->second;
}

CMethodID JNIMapper::GetMethodID(const std::string &className, const std::string &methodName)
{
  const CMethodID *id = FindMethod(className, methodName);
  return id ? *id : CMethodID();
}

std::string JNIMapper::GetClassPath(const std::string &className)
{
  auto mapped = mappings.find(className);
  return mapped != mappings.end() ? mapped->second.path : "";
}

const DecodedSig *JNIMapper::GetMappedMethod(const std::string &className, const std::string &methodName) const
{
  auto mapped = mappings.find(className);
  if (mapped == mappings.end())
    return nullptr;

  auto method = mapped->second.methods.find(methodName);
  return method != mapped->second.methods.end() ? &method->second : nullptr;
}

std::string JNIMapper::GetMethodName(const std::string &className, const std::string &methodName)
{
  const DecodedSig *method = GetMappedMethod(className, methodName);
  return method ? method->name : "";
}

std::string JNIMapper::GetMethodDescriptor(const std::string &className, const std::string &methodName)
{
  const DecodedSig *method = GetMappedMethod(className, methodName);
  return method ? method->sig : "";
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
