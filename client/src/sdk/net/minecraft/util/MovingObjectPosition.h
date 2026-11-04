#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/entity/Entity.h"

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
    int type = Sponge::Java::mapper->GetField<int>(typeF, this->GetInstance());

    CFieldID blockTypeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK");
    int blockType = Sponge::Java::mapper->GetField<int>(blockTypeF);

    return (type == blockType);
  }

  Entity GetEntityHit()
  {
    if (this->GetInstance() == nullptr)
      return Entity();

    CFieldID entityF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition", "entityHit");
    jobject entity = Sponge::Java::mapper->GetField<jobject>(entityF, this->GetInstance());

    return Entity(entity);
  }

private:
  jobject m_instance;
};