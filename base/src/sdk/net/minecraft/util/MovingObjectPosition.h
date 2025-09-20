#pragma once

#include <jni/jni.h>

#include "java/java.h"

namespace Sponge
{
  class MovingObjectPosition
  {
  public:
    MovingObjectPosition(jobject instance) : m_instance(instance) {};
    ~MovingObjectPosition()
    {
      Java::env->DeleteLocalRef(m_instance);
    }

    jobject GetInstance() { return m_instance; }

    bool IsTypeOfBlock()
    {
      if (m_instance == nullptr)
      {
        LOG_ERROR("MovingObjectPosition::IsTypeOfBlock: m_instance is null");
        return false;
      }

      CFieldID typeF = Java::mapper->GetFieldID("MovingObjectPosition", "typeOfHit");
      jint type = Java::mapper->GetField<jint>(typeF, m_instance);

      CFieldID blockTypeF = Java::mapper->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK");
      jint blockType = Java::mapper->GetField<jint>(blockTypeF);

      return (type == blockType);
    }

  private:
    jobject m_instance;
  };
}