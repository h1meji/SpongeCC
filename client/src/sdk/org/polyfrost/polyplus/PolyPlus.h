#pragma once

#include <mutex>

#include <jni/jni.h>

#include "java/java.h"

namespace PolyPlus
{
  // Looks up a PolyPlus class (not in our mappings) and keeps it as a global ref.
  // The class only exists once PolyPlus loaded it (or not at all without PolyPlus), so misses get retried.
  struct LazyClass
  {
    const char *name;
    jclass clazz = nullptr;
    Sponge::Java::ClassRetry retry;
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

      if (!retry.Begin())
        return false;

      clazz = static_cast<jclass>(Sponge::Java::KeepRef(Sponge::Java::GetClass(name)));
      if (!clazz)
        return false;

      justResolved = true;
      return true;
    }
  };
}
