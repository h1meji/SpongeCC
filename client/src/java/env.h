#pragma once

#include <jni/jni.h>

namespace Sponge::Java
{
  // The module thread's env, set by Java::Initialize
  inline JNIEnv *env = nullptr;

  // Set while JavaHook callbacks run, so the mapper and the SDK use the env of the thread they're called on
  inline thread_local JNIEnv *threadEnv = nullptr;

  // The env to use on the current thread: the hook thread's env inside a JavaHook callback, otherwise Java::env
  inline JNIEnv *Env() { return threadEnv ? threadEnv : env; }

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
}
