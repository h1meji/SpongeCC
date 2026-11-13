#pragma once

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

    CFieldID typeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition", "typeOfHit");
    int type = Sponge::Java::mapper->GetField<int>(typeF, m_instance);

    CFieldID blockTypeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK");
    int blockType = Sponge::Java::mapper->GetField<int>(blockTypeF);

    return (type == blockType);
  }

private:
  jobject m_instance = nullptr;
};