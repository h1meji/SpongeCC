#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>

#include <jni/jni.h>

#include "util/logger.h"

namespace Sponge::Java
{
  // The module thread's env, set by Java::Initialize
  inline JNIEnv *env = nullptr;

  // Set on the module thread, and on other threads while JavaHook callbacks run, so the mapper and the SDK use the
  // env of the thread they're called on
  inline thread_local JNIEnv *threadEnv = nullptr;

  // The env to use on the current thread: the hook thread's env inside a JavaHook callback, otherwise Java::env
  inline JNIEnv *Env(JavaVM *_vm)
  {
    if (threadEnv) return threadEnv;

    if (_vm == nullptr) return nullptr;

    JNIEnv *_env = nullptr;
    jint envResult = _vm->GetEnv((void **)&_env, JNI_VERSION_1_6);
    if (envResult == JNI_OK) return _env;

    LOG_WARNING("threadEnv and GetEnv() both returned null");
    return nullptr;
  }

  // Makes Env() return `e` on this thread until it goes out of scope (nests)
  struct ScopedThreadEnv
  {
    explicit ScopedThreadEnv(JNIEnv *e) : previous(threadEnv) { threadEnv = e; }
    ~ScopedThreadEnv() { threadEnv = previous; }
    ScopedThreadEnv(const ScopedThreadEnv &) = delete;
    ScopedThreadEnv &operator=(const ScopedThreadEnv &) = delete;

  private:
    JNIEnv *previous;
  };

  // Frees every local ref made while it's in scope, for code on threads that never return to java
  struct LocalFrame
  {
    LocalFrame(JNIEnv *e, jint capacity) : env(e)
    {
      if (env && env->PushLocalFrame(capacity) != 0)
      {
        env->ExceptionClear();
        env = nullptr;
      }
    }
    ~LocalFrame()
    {
      if (env)
        env->PopLocalFrame(nullptr);
    }
    LocalFrame(const LocalFrame &) = delete;
    LocalFrame &operator=(const LocalFrame &) = delete;

  private:
    JNIEnv *env;
  };

  // Counts the classes the JVM prepared since we attached, only when classEvents is true (needs JVMTI)
  inline std::atomic<uint32_t> preparedClasses{0};
  inline std::atomic<bool> classEvents{false};

  // Limits how often classes that aren't loaded yet get looked up, finding one means scanning every loaded class.
  // A miss is only retried once the JVM prepared another class, and at most every 2 seconds.
  struct ClassRetry
  {
    // True if a lookup is worth it now, and remembers that it was done
    bool Begin()
    {
      uint32_t count = preparedClasses;
      if (tried && classEvents && count == lastCount)
        return false;

      auto now = std::chrono::steady_clock::now();
      if (tried && now - lastTry < std::chrono::seconds(2))
        return false;

      tried = true;
      lastCount = count;
      lastTry = now;
      return true;
    }

  private:
    bool tried = false;
    uint32_t lastCount = 0;
    std::chrono::steady_clock::time_point lastTry{};
  };
}
