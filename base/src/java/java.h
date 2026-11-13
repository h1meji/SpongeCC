#pragma once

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

  jclass GetClass(std::string name);
  void ReleaseClass(jclass globalClass);
  const char *GetClassName(jclass clazz);
  std::string CheckVersion(nlohmann::json mappings, std::string name);
  MinecraftVersion GetMinecraftVersion();

  bool VerifyJavaEnvironment();

  bool SetupClassLoader();
  void CleanUpClassLoader();

  inline JNIEnv *Env() { return Java::Env(vm); }
}