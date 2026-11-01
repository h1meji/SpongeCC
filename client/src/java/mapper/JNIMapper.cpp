#include "JNIMapper.h"

#include "util/logger.h"
#include "util/strings.h"
#include "java/java.h"

JNIMapper::JNIMapper(const uint8_t *data, size_t length, JNIEnv *env, jvmtiEnv *tiEnv) : env(env), tiEnv(tiEnv)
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

    // Get all mapped classes.
    for (auto &[key, value] : mappings.items())
    {
      jclass clazz = GetClass(key);
      if (clazz)
      {
        classes[key] = clazz;
        LOG_DEBUG("Added '%s' to the class map. (%p)", key.c_str(), clazz);
      }

      // Get all mapped fields and methods.
      if (mappings[key].contains("fields"))
      {
        for (auto &[fKey, fValue] : mappings[key]["fields"].items())
        {
          CFieldID fieldId = GetFieldID(key, fKey);
          if (fieldId.fieldId)
          {
            fields[key + ":" + fKey] = fieldId;
            LOG_DEBUG("Added '%s' to the fields map. (%p)", fKey.c_str(), fieldId.fieldId);
          }
        }
      }

      if (mappings[key].contains("methods"))
      {
        for (auto &[mKey, mValue] : mappings[key]["methods"].items())
        {
          CMethodID methodId = GetMethodID(key, mKey);
          if (methodId.methodId)
          {
            methods[key + ":" + mKey] = methodId;
            LOG_DEBUG("Added '%s' to the methods map. (%p)", mKey.c_str(), methodId.methodId);
          }
        }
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
  for (auto &[key, value] : classes)
  {
    env->DeleteLocalRef(value);
  }
}

jclass JNIMapper::GetClass(const std::string &className, bool useMappings)
{
  if (className.empty())
  {
    LOG_ERROR("Cannot get class - class name is empty");
    return nullptr;
  }

  // Check if the class is already cached (most likely is)
  if (classes[className])
  {
    return classes[className];
  }

  if (!env)
  {
    LOG_ERROR("Cannot get class '%s' - JNI environment is null", className.c_str());
    return nullptr;
  }

  std::string classPath;
  if (useMappings)
  {
    // Get the class "path" from the mappings.
    if (!mappings.contains(className))
    {
      LOG_WARNING("Class '%s' not found in mappings", className.c_str());
      return nullptr;
    }

    if (!mappings[className].contains("name"))
    {
      LOG_WARNING("Missing 'name' field for class '%s'", className.c_str());
      return nullptr;
    }
    classPath = mappings[className]["name"].get<std::string>();
  }
  else
  {
    classPath = className;
  }

  return Sponge::Java::GetClass(classPath);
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

  // Check if the field is already cached (most likely is)
  std::string fullName = className + ":" + fieldName;
  if (fields[fullName].fieldId)
  {
    return fields[fullName];
  }

  if (!env)
  {
    LOG_ERROR("Cannot get field id '%s' of '%s' - JNI environment is null", fieldName.c_str(), className.c_str());
    return CFieldID();
  }

  jclass clazz = GetClass(className);
  if (!clazz)
  {
    LOG_ERROR("Failed to get class %s of field %s", className.c_str(), fieldName.c_str());
    return CFieldID();
  }

  // Get the field from the mappings.
  if (!mappings.contains(className))
  {
    LOG_WARNING("Class '%s' not found in mappings", className.c_str());
    return CFieldID();
  }

  if (!mappings[className].contains("fields"))
  {
    LOG_WARNING("Class '%s' not setup correctly in mappings, 'fields' missing", className.c_str());
    return CFieldID();
  }

  if (!mappings[className]["fields"].contains(fieldName))
  {
    LOG_WARNING("Field '%s' not found in class '%s' in mappings", fieldName.c_str(), className.c_str());
    return CFieldID();
  }

  DecodedSig decodedSig = DecodedSig(mappings[className]["fields"][fieldName].get<std::string>());

  jfieldID fieldId;
  if (decodedSig.isStatic)
  {
    fieldId = env->GetStaticFieldID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }
  else
  {
    fieldId = env->GetFieldID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }

  if (!fieldId)
  {
    LOG_ERROR("Failed to get field ID '%s' from the class '%s'", fieldName.c_str(), className.c_str());
    return CFieldID();
  }

  return CFieldID(fieldId, decodedSig.isStatic, clazz);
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

  // Check if the method is already cached (most likely is)
  std::string fullName = className + ":" + methodName;
  if (methods[fullName].methodId)
  {
    return methods[fullName];
  }

  if (!env)
  {
    LOG_ERROR("Cannot get method id '%s' of '%s' - JNI environment is null", methodName.c_str(), className.c_str());
    return CMethodID();
  }

  jclass clazz = GetClass(className);
  if (!clazz)
  {
    LOG_ERROR("Failed to get class %s of method %s", className.c_str(), methodName.c_str());
    return CMethodID();
  }

  // Get the method from the mappings.
  if (!mappings.contains(className))
  {
    LOG_WARNING("Class '%s' not found in mappings", className.c_str());
    return CMethodID();
  }

  if (!mappings[className].contains("methods"))
  {
    LOG_WARNING("Class '%s' not setup correctly in mappings, 'methods' missing", className.c_str());
    return CMethodID();
  }

  if (!mappings[className]["methods"].contains(methodName))
  {
    LOG_WARNING("Method '%s' not found in class '%s' in mappings", methodName.c_str(), className.c_str());
    return CMethodID();
  }

  DecodedSig decodedSig = DecodedSig(mappings[className]["methods"][methodName].get<std::string>());

  jmethodID methodId;
  if (decodedSig.isStatic)
  {
    methodId = env->GetStaticMethodID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }
  else
  {
    methodId = env->GetMethodID(clazz, decodedSig.name.c_str(), decodedSig.sig.c_str());
  }

  if (!methodId)
  {
    LOG_ERROR("Failed to get method ID '%s' from the class '%s'", methodName.c_str(), className.c_str());
    return CMethodID();
  }

  return CMethodID(methodId, decodedSig.isStatic, clazz);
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

DecodedSig::DecodedSig(std::string encoded)
{
  std::string isStatic = Strings::Split(encoded.c_str(), "|", 0);
  this->isStatic = isStatic == "S";
  this->sig = Strings::Split(encoded.c_str(), "|", 1);
  this->name = Strings::Split(encoded.c_str(), "|", 2);
}
