#pragma once

#include <jni/jni.h>
#include <jni/jvmti.h>

#include "java/mapper/JNIMapper.h"

namespace Sponge::Java
{
  inline JNIEnv* env = nullptr;
  inline jvmtiEnv* tiEnv = nullptr;
  inline JavaVM* vm = nullptr;
  inline bool initialized = false;
  inline std::unique_ptr<JNIMapper> mapper;

  void Initialize();
  void Shutdown();

  jclass GetClass(const char* name);
  void ReleaseClass(jclass globalClass);
  const char* GetClassName(jclass clazz);

  bool VerifyJavaEnvironment();
}