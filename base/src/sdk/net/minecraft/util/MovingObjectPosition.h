#pragma once

#include <jni/jni.h>

#include "java/java.h"

class MovingObjectPosition
{
public:
  MovingObjectPosition() {}
  MovingObjectPosition(jobject instance) : m_instance(instance)
  {
    if (instance != nullptr)
    {
      m_instance = Sponge::Java::env->NewGlobalRef(instance);
      Sponge::Java::env->DeleteLocalRef(instance);
    }
  };
  ~MovingObjectPosition()
  {
    if (m_instance != nullptr)
    {
      Sponge::Java::env->DeleteGlobalRef(m_instance);
      m_instance = nullptr;
    }
  }

  jobject GetInstance() { return m_instance; }

  bool IsTypeOfBlock()
  {
    if (m_instance == nullptr)
      return false;

    CFieldID typeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition", "typeOfHit");
    jint type = Sponge::Java::mapper->GetField<jint>(typeF, m_instance);

    CFieldID blockTypeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK");
    jint blockType = Sponge::Java::mapper->GetField<jint>(blockTypeF);

    return (type == blockType);
  }

private:
  jobject m_instance;
};