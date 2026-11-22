#pragma once

#include <chrono>
#include <mutex>

#include <jni/jni.h>

#include "java/java.h"

namespace PolyPlus
{
  // Looks up a PolyPlus class (not in our mappings) and keeps it as a global ref.
  // The class only exists once PolyPlus loaded it (or not at all without PolyPlus), so misses are retried at most
  // every 2 seconds: GetClass scans every loaded class.
  struct LazyClass
  {
    const char *name;
    jclass clazz = nullptr;
    std::chrono::steady_clock::time_point lastMiss{};
    std::mutex mutex;

    explicit LazyClass(const char *name) : name(name) {}

    jclass Get()
    {
      bool justResolved;
      return Resolve(justResolved) ? clazz : nullptr;
    }

    // justResolved is true the first time the class gets found, so the caller can look up its IDs once.
    bool Resolve(bool &justResolved)
    {
      justResolved = false;
      std::lock_guard<std::mutex> lock(mutex);
      if (clazz)
        return true;

      auto now = std::chrono::steady_clock::now();
      if (lastMiss != std::chrono::steady_clock::time_point{} && now - lastMiss < std::chrono::seconds(2))
        return false;

      jclass local = Sponge::Java::GetClass(name);
      if (!local)
      {
        lastMiss = now;
        return false;
      }

      clazz = static_cast<jclass>(Sponge::Java::Env()->NewGlobalRef(local));
      Sponge::Java::Env()->DeleteLocalRef(local);
      justResolved = true;
      return true;
    }
  };
}
