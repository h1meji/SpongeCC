#include "java.h"
#include "pch.h"

#include "util/logger.h"
#include "java/rsc.h"

bool Sponge::Java::Initialize()
{
  initialized = false;
  env = nullptr;
  tiEnv = nullptr;
  vm = nullptr;

  jsize count = 0;
  jint result = JNI_GetCreatedJavaVMs(&vm, 1, &count);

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
    envResult = vm->AttachCurrentThread((void **)&Java::env, nullptr);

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
    vm->DestroyJavaVM();
    return false;
  }

  jint tiResult = vm->GetEnv((void **)&tiEnv, JVMTI_VERSION);

  if (tiResult == JNI_OK && tiEnv != nullptr)
  {
    LOG_INFO("Successfully obtained JVMTI environment");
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

  mapper = std::make_unique<JNIMapper>(lunar_1_8_9, env, tiEnv);
  LOG_INFO("JNIMapper initialized with Lunar Client 1.8.9 mapping");

  return true;
}

void Sponge::Java::Shutdown()
{
  LOG_INFO("Cleaning up Java interface...");

  if (env != nullptr && vm != nullptr)
  {
    if (env->ExceptionCheck())
    {
      env->ExceptionClear();
    }

    vm->DetachCurrentThread();
    LOG_INFO("Detached from Java VM");
  }

  env = nullptr;
  tiEnv = nullptr;
  vm = nullptr;
  initialized = false;

  LOG_INFO("Java interface cleanup completed");
}

jclass Sponge::Java::GetClass(const char *name)
{
  if (name == nullptr || strlen(name) == 0)
  {
    LOG_ERROR("GetClass called with null or empty class name");
    return nullptr;
  }

  if (env == nullptr)
  {
    LOG_ERROR("GetClass called but Java environment is not initialized");
    return nullptr;
  }

  if (env->ExceptionCheck())
  {
    LOG_WARNING("Clearing pending exception before class lookup");
    env->ExceptionClear();
  }

  jclass localClass = env->FindClass(name);

  if (env->ExceptionCheck())
  {
    LOG_ERROR("Exception occurred while finding class '%s'", name);
    env->ExceptionDescribe();
    env->ExceptionClear();
    return nullptr;
  }

  if (localClass == nullptr)
  {
    LOG_ERROR("Class not found: %s", name);
    return nullptr;
  }

  jclass globalClass = (jclass)env->NewGlobalRef(localClass);

  env->DeleteLocalRef(localClass);

  if (globalClass == nullptr)
  {
    LOG_ERROR("Failed to create global reference for class: %s", name);
    return nullptr;
  }

  return globalClass;
}

void Sponge::Java::ReleaseClass(jclass globalClass)
{
  if (globalClass != nullptr && env != nullptr)
  {
    env->DeleteGlobalRef(globalClass);
  }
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