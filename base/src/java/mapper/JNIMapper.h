#pragma once

#include <string>
#include <map>
#include <set>
#include <mutex>

#include <jni/jni.h>
#include <jni/jvmti.h>
#include <nlohmann/json.hpp>

#include "util/logger.h"
#include "java/env.h"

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

struct MappedMethod
{
  std::string key;       // "Minecraft.getDebugFPS"
  std::string className; // JVM name, e.g. "ave"
  std::string name;      // JVM name, e.g. "ai"
  std::string desc;      // "()I"
};

struct MappedClass
{
  std::string path; // JVM name
  std::map<std::string, DecodedSig> fields;
  std::map<std::string, DecodedSig> methods;
};

class JNIMapper
{
public:
  JNIMapper(const uint8_t *data, size_t length, JNIEnv *env, jvmtiEnv *tiEnv, JavaVM *vm);
  void Shutdown();

public:
  std::vector<MappedMethod> GetMappedMethods() const;

  jclass GetClass(const std::string &className);
  CFieldID GetFieldID(const std::string &className, const std::string &fieldName);
  CMethodID GetMethodID(const std::string &className, const std::string &methodName);

  // Same, but null on a miss. The ids stay at the same address until Shutdown (see LazyField / LazyMethod).
  const CFieldID *FindField(const std::string &className, const std::string &fieldName);
  const CMethodID *FindMethod(const std::string &className, const std::string &methodName);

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
  JNIEnv *env; // the module thread's env
  jvmtiEnv *tiEnv;
  JavaVM *vm;

  // The current thread's env (a hook thread's env inside JavaHook callbacks), see java/env.h
  JNIEnv *Env() { return Sponge::Java::Env(vm); }

  void LoadMappings(const nlohmann::json &json);
  void ResolveClasses();
  const DecodedSig *GetMappedMethod(const std::string &className, const std::string &methodName) const;

  std::map<std::string, MappedClass> mappings;

  // Classes are global refs, so they stay valid outside the local frame they were found in.
  std::map<std::string, jclass> classes;
  std::map<std::string, CFieldID> fields;
  std::map<std::string, CMethodID> methods;

  // Classes that aren't loaded yet (GuiInventory before the inventory was opened, ...) get looked up again together.
  Sponge::Java::ClassRetry classRetry;
  std::set<std::string> unknownClasses; // not in the mappings, already logged
  // Fields / methods missing from the mappings or the loaded class, they won't show up later.
  std::set<std::string> fieldMisses;
  std::set<std::string> methodMisses;

  std::recursive_mutex cacheMutex;
};

inline bool CheckAndLogException(JNIEnv *env)
{
  if (env->ExceptionCheck())
  {
    // 1. Grab the exception object
    jthrowable exception = env->ExceptionOccurred();

    // 2. Clear it BEFORE making any further JNI calls
    env->ExceptionClear();

    // 3. Call Throwable.toString() to get "ExceptionClass: message"
    jclass throwableClass = env->GetObjectClass(exception);
    jmethodID toStringMethod = env->GetMethodID(throwableClass, "toString", "()Ljava/lang/String;");
    auto messageObj = (jstring)env->CallObjectMethod(exception, toStringMethod);

    const char *messageChars = env->GetStringUTFChars(messageObj, nullptr);

    // Log to stderr (or __android_log_print on Android)
    std::cerr << "JNI Exception: " << messageChars << std::endl;

    // 4. Clean up local references
    env->ReleaseStringUTFChars(messageObj, messageChars);
    env->DeleteLocalRef(messageObj);
    env->DeleteLocalRef(throwableClass);
    env->DeleteLocalRef(exception);

    return true;
  }

  return false;
}

template <typename>
inline constexpr bool alwaysFalse = false;

template <typename T>
inline T JNIMapper::GetField(CFieldID fieldId, jobject instance)
{
  if (!Env())
  {
    return T{};
  }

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
               ? Env()->GetStaticObjectField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetObjectField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticBooleanField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetBooleanField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticByteField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetByteField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticCharField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetCharField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticShortField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetShortField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticIntField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetIntField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    return static_cast<T>(
        fieldId.isStatic
            ? Env()->GetStaticLongField(fieldId.clazz, fieldId.fieldId)
            : Env()->GetLongField(instance, fieldId.fieldId));
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticFloatField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetFloatField(instance, fieldId.fieldId);
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    return fieldId.isStatic
               ? Env()->GetStaticDoubleField(fieldId.clazz, fieldId.fieldId)
               : Env()->GetDoubleField(instance, fieldId.fieldId);
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported field type for GetField");
  }
}

template <typename T>
inline void JNIMapper::SetField(CFieldID fieldId, T value, jobject instance)
{
  if (!Env())
  {
    return;
  }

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
        ? Env()->SetStaticObjectField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetObjectField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    fieldId.isStatic
        ? Env()->SetStaticBooleanField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetBooleanField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    fieldId.isStatic
        ? Env()->SetStaticByteField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetByteField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    fieldId.isStatic
        ? Env()->SetStaticCharField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetCharField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    fieldId.isStatic
        ? Env()->SetStaticShortField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetShortField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    fieldId.isStatic
        ? Env()->SetStaticIntField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetIntField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    fieldId.isStatic
        ? Env()->SetStaticLongField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetLongField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    fieldId.isStatic
        ? Env()->SetStaticFloatField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetFloatField(instance, fieldId.fieldId, value);
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    fieldId.isStatic
        ? Env()->SetStaticDoubleField(fieldId.clazz, fieldId.fieldId, value)
        : Env()->SetDoubleField(instance, fieldId.fieldId, value);
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported field type for SetField");
  }
}

template <typename T, typename... Args>
inline T JNIMapper::CallMethod(CMethodID methodId, jobject instance, Args... args)
{
  if (!Env())
  {
    return T{};
  }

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
    jobject rtn = methodId.isStatic
                      ? Env()->CallStaticObjectMethod(methodId.clazz, methodId.methodId, args...)
                      : Env()->CallObjectMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, bool>)
  {
    bool rtn = methodId.isStatic
               ? Env()->CallStaticBooleanMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallBooleanMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, byte>)
  {
    byte rtn = methodId.isStatic
               ? Env()->CallStaticByteMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallByteMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, char>)
  {
    char rtn = methodId.isStatic
               ? Env()->CallStaticCharMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallCharMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, short>)
  {
    short rtn = methodId.isStatic
               ? Env()->CallStaticShortMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallShortMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, int>)
  {
    int rtn = methodId.isStatic
               ? Env()->CallStaticIntMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallIntMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, long>)
  {
    long rtn = methodId.isStatic
               ? Env()->CallStaticLongMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallLongMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, float>)
  {
    float rtn = methodId.isStatic
               ? Env()->CallStaticFloatMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallFloatMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, double>)
  {
    double rtn = methodId.isStatic
               ? Env()->CallStaticDoubleMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallDoubleMethod(instance, methodId.methodId, args...);

    if (CheckAndLogException(Env()))
      return T{};
    return rtn;
  }
  else if constexpr (std::is_same_v<T, void>)
  {
    methodId.isStatic
               ? Env()->CallStaticVoidMethod(methodId.clazz, methodId.methodId, args...)
               : Env()->CallVoidMethod(instance, methodId.methodId, args...);

    CheckAndLogException(Env());
    return;
  }
  else
  {
    static_assert(alwaysFalse<T>, "Unsupported return type for CallMethod");
  }
}
