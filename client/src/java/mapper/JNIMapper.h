#pragma once

#include <string>
#include <map>
#include <set>
#include <mutex>
#include <chrono>

#include <jni/jni.h>
#include <jni/jvmti.h>
#include <nlohmann/json.hpp>

#include "util/logger.h"

struct DecodedSig
{
  bool isStatic;
  std::string sig;
  std::string name;

  DecodedSig(std::string encoded);
};

struct CFieldID
{
  jfieldID fieldId;
  bool isStatic;
  jclass clazz;

  CFieldID() : fieldId(nullptr), isStatic(false), clazz(nullptr) {}
  CFieldID(jfieldID fieldId, bool isStatic, jclass clazz)
      : fieldId(fieldId), isStatic(isStatic), clazz(clazz) {}
};

struct CMethodID
{
  jmethodID methodId;
  bool isStatic;
  jclass clazz;

  CMethodID() : methodId(nullptr), isStatic(false), clazz(nullptr) {}
  CMethodID(jmethodID methodId, bool isStatic, jclass clazz)
      : methodId(methodId), isStatic(isStatic), clazz(clazz) {}
};

class JNIMapper
{
public:
  JNIMapper(const uint8_t *data, size_t length, JNIEnv *env, jvmtiEnv *tiEnv);
  void Shutdown();

public:
  jclass GetClass(const std::string &className, bool useMappings = true);
  CFieldID GetFieldID(const std::string &className, const std::string &fieldName);
  CMethodID GetMethodID(const std::string &className, const std::string &methodName);

  // Raw mapped names as the JVM sees them (for JavaHook::Hook). Empty if not in the mappings.
  std::string GetClassPath(const std::string &className);
  std::string GetMethodName(const std::string &className, const std::string &methodName);
  std::string GetMethodDescriptor(const std::string &className, const std::string &methodName);

  template <typename T>
  T GetField(CFieldID fieldId, jobject instance = nullptr);

  template <typename T>
  void SetField(CFieldID fieldId, T value, jobject instance = nullptr);

  template <typename T, typename... Args>
  T CallMethod(CMethodID methodId, jobject instance, Args... args);

private:
  JNIEnv *env;
  jvmtiEnv *tiEnv;
  nlohmann::json mappings;

  // Classes are global refs, so they stay valid outside the local frame they were found in.
  std::map<std::string, jclass> classes;
  std::map<std::string, CFieldID> fields;
  std::map<std::string, CMethodID> methods;

  // A class that isn't loaded yet (GuiInventory before the inventory was opened, ...) gets looked up again
  // at most once per ClassRetryInterval, finding it means scanning every loaded class.
  static constexpr std::chrono::seconds ClassRetryInterval{2};
  std::map<std::string, std::chrono::steady_clock::time_point> classMisses;
  // Fields / methods missing from the mappings or the loaded class, they won't show up later.
  std::set<std::string> fieldMisses;
  std::set<std::string> methodMisses;

  std::recursive_mutex cacheMutex;
};

template <typename>
inline constexpr bool alwaysFalse = false;

template <typename T>
inline T JNIMapper::GetField(CFieldID fieldId, jobject instance)
{
  if (!fieldId.fieldId)
  {
    return T{};
  }

  if (!fieldId.isStatic && !instance)
  {
    return T{};
  }

  if constexpr (std::is_same_v<T, jobject>)
  {
    return fieldId.isStatic
               ? env->GetStaticObjectField(fieldId.clazz, fieldId.fieldId)
               : env->GetObjectField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    return fieldId.isStatic
               ? env->GetStaticBooleanField(fieldId.clazz, fieldId.fieldId)
               : env->GetBooleanField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    return fieldId.isStatic
               ? env->GetStaticByteField(fieldId.clazz, fieldId.fieldId)
               : env->GetByteField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    return fieldId.isStatic
               ? env->GetStaticCharField(fieldId.clazz, fieldId.fieldId)
               : env->GetCharField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    return fieldId.isStatic
               ? env->GetStaticShortField(fieldId.clazz, fieldId.fieldId)
               : env->GetShortField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    return fieldId.isStatic
               ? env->GetStaticIntField(fieldId.clazz, fieldId.fieldId)
               : env->GetIntField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    return static_cast<T>(
        fieldId.isStatic
            ? env->GetStaticLongField(fieldId.clazz, fieldId.fieldId)
            : env->GetLongField(instance, fieldId.fieldId));
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    return fieldId.isStatic
               ? env->GetStaticFloatField(fieldId.clazz, fieldId.fieldId)
               : env->GetFloatField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    return fieldId.isStatic
               ? env->GetStaticDoubleField(fieldId.clazz, fieldId.fieldId)
               : env->GetDoubleField(instance, fieldId.fieldId);
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported field type for GetField");
  }
}

template <typename T>
inline void JNIMapper::SetField(CFieldID fieldId, T value, jobject instance)
{
  if (!fieldId.fieldId)
  {
    return;
  }

  if (!fieldId.isStatic && !instance)
  {
    return;
  }

  if constexpr (std::is_same_v<T, jobject>)
  {
    fieldId.isStatic
        ? env->SetStaticObjectField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetObjectField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    fieldId.isStatic
        ? env->SetStaticBooleanField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetBooleanField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    fieldId.isStatic
        ? env->SetStaticByteField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetByteField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    fieldId.isStatic
        ? env->SetStaticCharField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetCharField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    fieldId.isStatic
        ? env->SetStaticShortField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetShortField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    fieldId.isStatic
        ? env->SetStaticIntField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetIntField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    fieldId.isStatic
        ? env->SetStaticLongField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetLongField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    fieldId.isStatic
        ? env->SetStaticFloatField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetFloatField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    fieldId.isStatic
        ? env->SetStaticDoubleField(fieldId.clazz, fieldId.fieldId, value)
        : env->SetDoubleField(instance, fieldId.fieldId, value);
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported field type for SetField");
  }
}

template <typename T, typename... Args>
inline T JNIMapper::CallMethod(CMethodID methodId, jobject instance, Args... args)
{
  if (!methodId.methodId)
  {
    return T{};
  }

  if (!methodId.isStatic && !instance)
  {
    return T{};
  }

  if constexpr (std::is_same_v<T, jobject>)
  {
    return methodId.isStatic
               ? env->CallStaticObjectMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallObjectMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    return methodId.isStatic
               ? env->CallStaticBooleanMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallBooleanMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    return methodId.isStatic
               ? env->CallStaticByteMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallByteMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    return methodId.isStatic
               ? env->CallStaticCharMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallCharMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    return methodId.isStatic
               ? env->CallStaticShortMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallShortMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    return methodId.isStatic
               ? env->CallStaticIntMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallIntMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    return methodId.isStatic
               ? env->CallStaticLongMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallLongMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    return methodId.isStatic
               ? env->CallStaticFloatMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallFloatMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    return methodId.isStatic
               ? env->CallStaticDoubleMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallDoubleMethod(instance, methodId.methodId, args...);
  }
  else if constexpr (std::is_same_v<T, void>)
  {
    return methodId.isStatic
               ? env->CallStaticVoidMethod(methodId.clazz, methodId.methodId, args...)
               : env->CallVoidMethod(instance, methodId.methodId, args...);
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported return type for CallMethod");
  }
}
