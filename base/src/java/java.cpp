#include "java.h"
#include "pch.h"

#include <mutex>
#include <string_view>

#include <nlohmann/json.hpp>

#include "util/logger.h"
#include "java/rsc.h"

#include "gui/gui.h"

namespace
{
  std::mutex g_keptRefsMutex;
  std::vector<jobject> g_keptRefs;

  void JNICALL OnClassPrepare(jvmtiEnv *, JNIEnv *, jthread, jclass)
  {
    Sponge::Java::preparedClasses++;
  }
}

bool Sponge::Java::Initialize()
{
  initialized = false;
  env = nullptr;
  tiEnv = nullptr;
  vm = nullptr;

  // resolved from the game's own jvm.dll at runtime, so we don't link against a JDK's jvm.lib
  using GetCreatedJavaVMs_t = jint(JNICALL *)(JavaVM **, jsize, jsize *);
  HMODULE jvmModule = GetModuleHandleA("jvm.dll");
  if (!jvmModule)
  {
    LOG_ERROR("jvm.dll is not loaded in this process");
    return false;
  }

  auto getCreatedJavaVMs = reinterpret_cast<GetCreatedJavaVMs_t>(reinterpret_cast<void *>(GetProcAddress(jvmModule, "JNI_GetCreatedJavaVMs")));
  if (!getCreatedJavaVMs)
  {
    LOG_ERROR("Failed to find JNI_GetCreatedJavaVMs in jvm.dll");
    return false;
  }

  jsize count = 0;
  jint result = getCreatedJavaVMs(&vm, 1, &count);

  if (result != JNI_OK)
  {
    LOG_ERROR("Failed to get created Java VMs. Error code: %d", result);
    return false;
  }

  if (count == 0)
  {
    LOG_WARNING("No Java VMs found in current thread");
    return false;
  }

  if (vm == nullptr)
  {
    LOG_ERROR("Retrieved Java VM is null despite count > 0");
    return false;
  }

  LOG_INFO("Found %d Java VM(s), attempting to get environment", count);

  jint envResult = vm->GetEnv((void **)&Java::env, JNI_VERSION_1_6);

  if (envResult == JNI_OK)
  {
    LOG_INFO("Successfully got Java environment");
  }
  else if (envResult == JNI_EDETACHED)
  {
    LOG_INFO("Current thread not attached to VM, attempting to attach...");
    envResult = vm->AttachCurrentThreadAsDaemon((void **)&Java::env, nullptr);

    if (envResult == JNI_OK)
    {
      LOG_INFO("Successfully attached to Java VM");
    }
    else
    {
      LOG_ERROR("Failed to attach current thread to Java VM. Error code: %d", envResult);
      Java::env = nullptr;
      return false;
    }
  }
  else if (envResult == JNI_EVERSION)
  {
    LOG_ERROR("JNI version not supported. Requested: JNI_VERSION_1_6");
    return false;
  }
  else
  {
    LOG_ERROR("Failed to get Java environment. Error code: %d", envResult);
    return false;
  }

  if (env == nullptr)
  {
    LOG_ERROR("Java environment is null after successful attachment");
    return false;
  }

  threadEnv = env;

  jint tiResult = vm->GetEnv((void **)&tiEnv, JVMTI_VERSION);

  if (tiResult == JNI_OK && tiEnv != nullptr)
  {
    LOG_INFO("Successfully obtained JVMTI environment");

    jvmtiEventCallbacks callbacks{};
    callbacks.ClassPrepare = &OnClassPrepare;
    classEvents = tiEnv->SetEventCallbacks(&callbacks, sizeof(callbacks)) == JVMTI_ERROR_NONE &&
                  tiEnv->SetEventNotificationMode(JVMTI_ENABLE, JVMTI_EVENT_CLASS_PREPARE, nullptr) == JVMTI_ERROR_NONE;
    if (!classEvents)
      LOG_WARNING("ClassPrepare events are unavailable, missing classes get looked up every 2 seconds");
  }
  else
  {
    LOG_WARNING("Failed to get JVMTI environment (error code: %d). JVMTI features will be unavailable", tiResult);
    Java::tiEnv = nullptr;
  }

  if (!VerifyJavaEnvironment())
  {
    LOG_ERROR("Java environment verification failed");
    return false;
  }

  initialized = true;
  LOG_INFO("Java interface initialized successfully");

  if (!SetupClassLoader())
  {
    LOG_WARNING("Failed to set up ClassLoader");
  }
  else
  {
    LOG_INFO("ClassLoader set up successfully");
  }

  minecraftVersion = GetMinecraftVersion();

  switch (minecraftVersion)
  {
  case LUNAR_1_8_9:
    LOG_INFO("Initializing JNIMapper with Lunar Client 1.8.9 mapping");
    mapper = std::make_unique<JNIMapper>(lunar_1_8_9, sizeof(lunar_1_8_9), env, tiEnv, vm);
    LOG_INFO("JNIMapper initialized with Lunar Client 1.8.9 mapping");
    break;
  case VANILLA_1_8_9:
    LOG_INFO("Initializing JNIMapper with Vanilla 1.8.9 mapping");
    mapper = std::make_unique<JNIMapper>(vanilla_1_8_9, sizeof(vanilla_1_8_9), env, tiEnv, vm);
    LOG_INFO("JNIMapper initialized with Vanilla 1.8.9 mapping");
    break;
  case FORGE_1_8_9:
    LOG_INFO("Initializing JNIMapper with Forge 1.8.9 mapping");
    mapper = std::make_unique<JNIMapper>(forge_1_8_9, sizeof(forge_1_8_9), env, tiEnv, vm);
    LOG_INFO("JNIMapper initialized with Forge 1.8.9 mapping");
    break;
  case FABRIC_1_8_9:
    LOG_INFO("Initializing JNIMapper with Fabric 1.8.9 mapping");
    mapper = std::make_unique<JNIMapper>(fabric_1_8_9, sizeof(fabric_1_8_9), env, tiEnv, vm);
    LOG_INFO("JNIMapper initialized with Fabric 1.8.9 mapping");
    break;
  default:
    LOG_ERROR("Minecraft version could not befound, or minecraft version is invalid.");
    return false;
  }

  return true;
}

void Sponge::Java::Shutdown()
{
  if (mapper)
    mapper->Shutdown();

  CleanUpClassLoader();
  LOG_INFO("ClassLoader cleaned up");

  LOG_INFO("Cleaning up Java interface...");

  if (env != nullptr && vm != nullptr)
  {
    if (env->ExceptionCheck())
    {
      env->ExceptionClear();
    }

    {
      std::lock_guard lock(g_keptRefsMutex);
      for (jobject ref : g_keptRefs)
        env->DeleteGlobalRef(ref);
      g_keptRefs.clear();
    }

    if (tiEnv)
    {
      classEvents = false;
      tiEnv->SetEventNotificationMode(JVMTI_DISABLE, JVMTI_EVENT_CLASS_PREPARE, nullptr);
      tiEnv->DisposeEnvironment();

      // OnClassPrepare may still be returning on another thread
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    vm->DetachCurrentThread();
    LOG_INFO("Detached from Java VM");
  }

  env = nullptr;
  threadEnv = nullptr;
  tiEnv = nullptr;
  vm = nullptr;
  initialized = false;

  LOG_INFO("Java interface cleanup completed");
}

jclass Sponge::Java::GetClass(const std::string &name)
{
  if (name.empty())
  {
    LOG_ERROR("Cannot get class - class name is empty");
    return nullptr;
  }

  std::map<std::string, jclass, std::less<>> classes{{name, nullptr}};
  FindClasses(classes);
  return classes.begin()->second;
}

void Sponge::Java::FindClasses(std::map<std::string, jclass, std::less<>> &classes)
{
  JNIEnv *currentEnv = Env();
  if (!currentEnv)
  {
    LOG_ERROR("Cannot get classes - JNI environment is null");
    return;
  }

  size_t missing = 0;
  for (auto &[name, clazz] : classes)
    missing += clazz == nullptr;

  if (tiEnv && missing > 0)
  {
    jint classCount = 0;
    jclass *loaded = nullptr;

    if (tiEnv->GetLoadedClasses(&classCount, &loaded) == JVMTI_ERROR_NONE && loaded)
    {
      for (int i = 0; i < classCount; ++i)
      {
        // keep going after the last match only to release the remaining refs
        if (missing > 0)
        {
          char *signatureBuffer = nullptr;

          if (tiEnv->GetClassSignature(loaded[i], &signatureBuffer, nullptr) == JVMTI_ERROR_NONE && signatureBuffer)
          {
            // Signatures look like "Lnet/minecraft/client/Minecraft;"
            std::string_view signature(signatureBuffer);
            if (signature.size() > 2 && signature.front() == 'L')
            {
              auto it = classes.find(signature.substr(1, signature.size() - 2));
              if (it != classes.end() && !it->second)
              {
                it->second = (jclass)currentEnv->NewLocalRef(loaded[i]);
                missing--;
              }
            }
            tiEnv->Deallocate((unsigned char *)signatureBuffer);
          }
        }
        currentEnv->DeleteLocalRef(loaded[i]);
      }
      tiEnv->Deallocate((unsigned char *)loaded);
    }
  }

  if (missing == 0)
    return;

  for (auto &[name, clazz] : classes)
  {
    if (clazz)
      continue;

    clazz = currentEnv->FindClass(name.c_str());
    if (currentEnv->ExceptionCheck())
      currentEnv->ExceptionClear();
  }
}

jobject Sponge::Java::KeepRef(jobject local)
{
  if (!local)
    return nullptr;

  jobject global = Env()->NewGlobalRef(local);
  Env()->DeleteLocalRef(local);

  std::lock_guard lock(g_keptRefsMutex);
  g_keptRefs.push_back(global);
  return global;
}

void Sponge::Java::ReleaseClass(jclass globalClass)
{
  if (globalClass != nullptr && env != nullptr)
  {
    env->DeleteGlobalRef(globalClass);
  }
}

std::string Sponge::Java::CheckVersion(const nlohmann::json &mappings, const std::string &name)
{
  if (mappings.contains(name) && mappings[name].contains("Minecraft") && mappings[name].contains("theMinecraft") && mappings[name].contains("launchedVersion"))
  {
    std::string Minecraft = mappings[name]["Minecraft"].get<std::string>();
    std::string theMinecraft = mappings[name]["theMinecraft"].get<std::string>();
    std::string launchedVersion = mappings[name]["launchedVersion"].get<std::string>();

    DecodedSig theMinecraftDec(theMinecraft);
    DecodedSig launchedVersionDec(launchedVersion);

    LOG_INFO("Checking: %s", name.c_str());

    jclass minecraftClass = GetClass(Minecraft);
    if (minecraftClass)
    {
      jfieldID theMinecraftField = env->GetStaticFieldID(minecraftClass, theMinecraftDec.name.c_str(), theMinecraftDec.sig.c_str());
      if (env->ExceptionCheck())
        env->ExceptionClear();
      jfieldID launchedVersionField = env->GetFieldID(minecraftClass, launchedVersionDec.name.c_str(), launchedVersionDec.sig.c_str());
      if (env->ExceptionCheck())
        env->ExceptionClear();
      if (theMinecraftField && launchedVersionField)
      {
        jobject theMinecraftObj = env->GetStaticObjectField(minecraftClass, theMinecraftField);
        if (theMinecraftObj)
        {
          jstring launchedVersionStrObj = (jstring)env->GetObjectField(theMinecraftObj, launchedVersionField);
          if (launchedVersionStrObj)
          {
            const char *chars = env->GetStringUTFChars(launchedVersionStrObj, nullptr);
            std::string launchedVersionStr(chars);
            env->ReleaseStringUTFChars(launchedVersionStrObj, chars);

            env->DeleteLocalRef(minecraftClass);
            env->DeleteLocalRef(theMinecraftObj);
            env->DeleteLocalRef(launchedVersionStrObj);
            return launchedVersionStr;
          }

          env->DeleteLocalRef(launchedVersionStrObj);
        }

        env->DeleteLocalRef(theMinecraftObj);
      }
    }

    env->DeleteLocalRef(minecraftClass);
  }
  return "";
}

Sponge::Java::MinecraftVersion Sponge::Java::GetMinecraftVersion()
{
  std::string versionsStr(reinterpret_cast<const char *>(versions), sizeof(versions));
  nlohmann::json mappings = nlohmann::json::parse(versionsStr, nullptr, false); // no exceptions
  if (mappings.is_discarded() || !mappings.is_object())
  {
    LOG_ERROR("Failed to parse the embedded version mappings");
    return UNKOWN;
  }

  // Lunar Client
  std::string lunarVersion = CheckVersion(mappings, "lunar_1_8_9");
  if (lunarVersion == "1.8.9")
    return LUNAR_1_8_9;

  if (CheckVersion(mappings, "vanilla_1_8_9") == "1.8.9")
    return VANILLA_1_8_9;

  if (CheckVersion(mappings, "forge_1_8_9").find("1.8.9-forge") != std::string::npos) // Because Forge includes its own version in version string :(
    return FORGE_1_8_9;

  if (CheckVersion(mappings, "fabric_1_8_9").find("1.8.9") != std::string::npos)
    return FABRIC_1_8_9;

  return UNKOWN;
}

bool Sponge::Java::VerifyJavaEnvironment()
{
  if (env == nullptr)
  {
    LOG_ERROR("Java environment is null during verification");
    return false;
  }

  jclass stringClass = env->FindClass("java/lang/String");
  if (stringClass == nullptr)
  {
    LOG_ERROR("Failed to find java.lang.String class - JNI environment may be corrupted");
    env->ExceptionClear();
    return false;
  }

  env->DeleteLocalRef(stringClass);

  if (env->ExceptionCheck())
  {
    LOG_WARNING("Pending Java exception detected during verification");
    env->ExceptionDescribe();
    env->ExceptionClear();
    return false;
  }

  return true;
}

bool Sponge::Java::SetupClassLoader()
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

  LocalFrame frame(env, 64);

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

      jstring className = env->NewStringUTF("net/minecraft/client/Minecraft");
      jobject minecraftClass = env->CallObjectMethod(threadClassLoader, findClassMethod, className);

      if (env->ExceptionCheck())
        env->ExceptionClear();

      if (minecraftClass)
      {
        classLoader = env->NewGlobalRef(threadClassLoader);
        foundClassLoader = true;

        LOG_INFO("ClassLoader found! Successfully located suitable ClassLoader in thread %d/%d", i + 1, threadsCount);

        env->DeleteLocalRef(minecraftClass);
        env->DeleteLocalRef(thread);
        break;
      }

      env->DeleteLocalRef(threadClassLoader);
      env->DeleteLocalRef(className);
    }

    env->DeleteLocalRef(thread);
  }

  env->DeleteLocalRef(threadsArray);
  env->DeleteLocalRef(threadsSet);
  env->DeleteLocalRef(stackTracesMap);

  if (!foundClassLoader)
  {
    LOG_WARNING("Target class 'net/minecraft/client/Minecraft' could not be loaded by any available ClassLoader");
  }

  return foundClassLoader;
}

void Sponge::Java::CleanUpClassLoader()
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

  env->DeleteGlobalRef(classLoader);
  classLoader = nullptr;

  LOG_INFO("ClassLoader cleanup completed successfully");
}