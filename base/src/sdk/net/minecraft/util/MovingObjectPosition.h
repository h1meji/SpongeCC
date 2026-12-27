#pragma once

#include <atomic>

#include <jni/jni.h>

#include "java/java.h"

class MovingObjectPosition
{
public:
  MovingObjectPosition() {}
  MovingObjectPosition(jobject instance) : m_instance(instance)
  {
  }
  ~MovingObjectPosition()
  {
  }

  jobject GetInstance() { return m_instance; }

  bool IsTypeOfBlock()
  {
    if (this->GetInstance() == nullptr)
      return false;

    // typeOfHit and BLOCK are enum constants (objects), compare them by identity
    static Sponge::Java::LazyField typeF{"MovingObjectPosition", "typeOfHit"};
    jobject type = Sponge::Java::mapper->GetField<jobject>(typeF, this->GetInstance());

    static std::atomic<jobject> blockType{nullptr};
    if (!blockType)
    {
      static Sponge::Java::LazyField blockTypeF{"MovingObjectPosition$MovingObjectType", "BLOCK"};
      blockType = Sponge::Java::KeepRef(Sponge::Java::mapper->GetField<jobject>(blockTypeF));
    }

    return type && blockType && Sponge::Java::Env()->IsSameObject(type, blockType);
  }

private:
  jobject m_instance = nullptr;
};