#include "JNIMapper.h"

#include "util/logger.h"
#include "util/strings.h"

JNIMapper::JNIMapper(const uint8_t *data, JNIEnv *env, jvmtiEnv *tiEnv) : env(env), tienv(tiEnv), classLoader(nullptr), findClassMethod(nullptr)
{
  if (!env)
  {
    LOG_ERROR("JNI environment is null - cannot initialize JNIMapper");
    return;
  }

  // Turn "data" into nlohmann::json.
  mappings = nlohmann::json::parse(data);
  LOG_INFO("Loaded %d mappings from JSON data", mappings.size() - 1);

  // Load all classes.
  SetupClassLoader();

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

void JNIMapper::Shutdown()
{
  CleanUpClassLoader();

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

  jclass foundClass = nullptr;

  if (classLoader && findClassMethod)
  {
    jint classCount = 0;
    jclass *classes = nullptr;

    tienv->GetLoadedClasses(&classCount, &classes);

    for (int i = 0; i < classCount; ++i)
    {
      char *signatureBuffer = nullptr;

      tienv->GetClassSignature(classes[i], &signatureBuffer, nullptr);
      std::string signature = signatureBuffer;
      tienv->Deallocate((unsigned char *)signatureBuffer);

      signature = signature.substr(1);
      signature.pop_back();
      if (signature == classPath)
      {
        foundClass = (jclass)env->NewLocalRef(classes[i]);
      }
      env->DeleteLocalRef(classes[i]);
    }
    tienv->Deallocate((unsigned char *)classes);
  }

  if (!foundClass)
  {
    foundClass = env->FindClass(classPath.c_str());
    if (env->ExceptionCheck())
    {
      env->ExceptionClear();
    }
  }

  return foundClass;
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
    LOG_ERROR("Cannot get field id '%s' of '%s' - JNI environment is null", fieldName, className);
    return CFieldID();
  }

  jclass clazz = GetClass(className);
  if (!clazz)
  {
    LOG_ERROR("Failed to get class %s of field %s", className, fieldName);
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
    LOG_ERROR("Cannot get method id '%s' of '%s' - JNI environment is null", methodName, className);
    return CMethodID();
  }

  jclass clazz = GetClass(className);
  if (!clazz)
  {
    LOG_ERROR("Failed to get class %s of method %s", className, methodName);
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

bool JNIMapper::SetupClassLoader()
{
  if (classLoader)
  {
    LOG_INFO("ClassLoader already initialized, skipping setup");
    return true;
  }

  if (!env)
  {
    LOG_ERROR("JNI environment is null - cannot initialize ClassLoader");
    return false;
  }

  jclass threadClass = env->FindClass("java/lang/Thread");
  jclass mapClass = env->FindClass("java/util/Map");
  jclass setClass = env->FindClass("java/util/Set");
  jclass classLoaderClass = env->FindClass("java/lang/ClassLoader");

  if (!threadClass || !mapClass || !setClass || !classLoaderClass)
  {
    LOG_ERROR("Failed to locate one or more required Java classes (Thread, Map, Set, ClassLoader)");
    return false;
  }

  jmethodID getAllStackTracesMethod = env->GetStaticMethodID(threadClass, "getAllStackTraces", "()Ljava/util/Map;");
  jmethodID keySetMethod = env->GetMethodID(mapClass, "keySet", "()Ljava/util/Set;");
  jmethodID toArrayMethod = env->GetMethodID(setClass, "toArray", "()[Ljava/lang/Object;");
  jmethodID getContextClassLoaderMethod = env->GetMethodID(threadClass, "getContextClassLoader", "()Ljava/lang/ClassLoader;");
  jmethodID currentThreadMethod = env->GetStaticMethodID(threadClass, "currentThread", "()Ljava/lang/Thread;");
  findClassMethod = env->GetMethodID(classLoaderClass, "findClass", "(Ljava/lang/String;)Ljava/lang/Class;");

  if (!getAllStackTracesMethod || !keySetMethod || !toArrayMethod || !getContextClassLoaderMethod || !currentThreadMethod || !findClassMethod)
  {
    LOG_ERROR("Failed to retrieve one or more required method IDs for Java reflection");
    return false;
  }

  jobject stackTracesMap = env->CallStaticObjectMethod(threadClass, getAllStackTracesMethod);
  if (!stackTracesMap)
  {
    LOG_ERROR("Failed to retrieve thread stack traces map");
    return false;
  }

  jobject threadsSet = env->CallObjectMethod(stackTracesMap, keySetMethod);
  if (!threadsSet)
  {
    LOG_ERROR("Failed to extract threads set from stack traces map");
    env->DeleteLocalRef(stackTracesMap);
    return false;
  }

  jobjectArray threadsArray = (jobjectArray)env->CallObjectMethod(threadsSet, toArrayMethod);
  if (!threadsArray)
  {
    LOG_ERROR("Failed to convert threads set to array");
    env->DeleteLocalRef(stackTracesMap);
    env->DeleteLocalRef(threadsSet);
    return false;
  }

  jint threadsCount = env->GetArrayLength(threadsArray);
  LOG_INFO("Found %d active threads to search through", threadsCount);

  bool foundClassLoader = false;

  std::string targetClassNameString = mappings["Minecraft"]["name"].get<std::string>();
  const char *targetClassName = targetClassNameString.c_str();
  LOG_INFO("Searching for ClassLoader capable of loading target class: '%s'", targetClassName);

  jstring targetClassNameStr = env->NewStringUTF(targetClassName);
  if (!targetClassNameStr)
  {
    LOG_ERROR("Failed to create Java string for target class name: '%s'", targetClassName);
    env->DeleteLocalRef(threadsArray);
    env->DeleteLocalRef(stackTracesMap);
    env->DeleteLocalRef(threadsSet);
    return false;
  }

  int threadsSearched = 0;
  int classLoadersTested = 0;

  for (jint i = 0; i < threadsCount && !foundClassLoader; i++)
  {
    jobject thread = env->GetObjectArrayElement(threadsArray, i);
    if (!thread)
      continue;

    jobject threadClassLoader = env->CallObjectMethod(thread, getContextClassLoaderMethod);

    if (threadClassLoader)
    {
      classLoadersTested++;
      jobject minecraftClass = env->CallObjectMethod(threadClassLoader, findClassMethod, targetClassNameStr);

      if (env->ExceptionCheck())
        env->ExceptionClear();

      if (minecraftClass)
      {
        classLoader = threadClassLoader;
        foundClassLoader = true;

        LOG_INFO("ClassLoader found! Successfully located suitable ClassLoader in thread %d/%d", i + 1, threadsCount);

        env->DeleteLocalRef(minecraftClass);
        env->DeleteLocalRef(thread);
        break;
      }
    }

    env->DeleteLocalRef(thread);
  }

  env->DeleteLocalRef(targetClassNameStr);
  env->DeleteLocalRef(threadsArray);
  env->DeleteLocalRef(stackTracesMap);
  env->DeleteLocalRef(threadsSet);

  if (!foundClassLoader)
  {
    LOG_ERROR("Target class '%s' could not be loaded by any available ClassLoader", targetClassName);
  }

  return foundClassLoader;
}

void JNIMapper::CleanUpClassLoader()
{
  LOG_INFO("Cleaning up ClassLoader resources...");

  if (!classLoader)
  {
    LOG_INFO("ClassLoader already null, nothing to clean up");
    return;
  }

  if (!env)
  {
    LOG_WARNING("JNI environment is null during cleanup - potential memory leak");
    classLoader = nullptr;
    return;
  }

  env->DeleteLocalRef(classLoader);
  classLoader = nullptr;

  LOG_INFO("ClassLoader cleanup completed successfully");
}

DecodedSig::DecodedSig(std::string encoded)
{
  std::string isStatic = Strings::Split(encoded.c_str(), "|", 0);
  this->isStatic = isStatic == "S";
  this->sig = Strings::Split(encoded.c_str(), "|", 1);
  this->name = Strings::Split(encoded.c_str(), "|", 2);
}
