#pragma once

#include <atomic>
#include <map>
#include <memory>
#include <string>

#include <jni/jni.h>
#include <jni/jvmti.h>

#include "java/env.h"
#include "java/mapper/JNIMapper.h"

namespace Sponge::Java
{
  enum MinecraftVersion
  {
    UNKOWN,
    LUNAR_1_8_9,
    VANILLA_1_8_9,
    FORGE_1_8_9,
    FABRIC_1_8_9
  };

  inline jvmtiEnv *tiEnv = nullptr;
  inline JavaVM *vm = nullptr;
  inline bool initialized = false;
  inline std::unique_ptr<JNIMapper> mapper;
  inline MinecraftVersion minecraftVersion;
  inline jobject classLoader;
  inline jmethodID findClassMethod;

  bool Initialize();
  void Shutdown();

  jclass GetClass(const std::string &name);
  // Fills in a local ref for every class that is loaded, with a single scan. Keys are internal names.
  void FindClasses(std::map<std::string, jclass, std::less<>> &classes);

  // Turns a local ref into a global ref that lives until Java::Shutdown releases it
  jobject KeepRef(jobject local);
  void ReleaseClass(jclass globalClass);
  const char *GetClassName(jclass clazz);
  std::string CheckVersion(const nlohmann::json &mappings, const std::string &name);
  MinecraftVersion GetMinecraftVersion();

  bool VerifyJavaEnvironment();

  bool SetupClassLoader();
  void CleanUpClassLoader();

  inline JNIEnv *Env() { return Java::Env(vm); }

  // Look an id up once and remember it, so getters don't go through the mapper on every call.
  // Misses do go back to the mapper, the class might be loaded by then.
  struct LazyField
  {
    const char *className;
    const char *fieldName;
    std::atomic<const CFieldID *> cached{nullptr};

    operator CFieldID()
    {
      const CFieldID *id = cached;
      if (!id)
      {
        id = mapper->FindField(className, fieldName);
        cached = id;
      }
      return id ? *id : CFieldID();
    }
  };

  struct LazyMethod
  {
    const char *className;
    const char *methodName;
    std::atomic<const CMethodID *> cached{nullptr};

    operator CMethodID()
    {
      const CMethodID *id = cached;
      if (!id)
      {
        id = mapper->FindMethod(className, methodName);
        cached = id;
      }
      return id ? *id : CMethodID();
    }
  };
}