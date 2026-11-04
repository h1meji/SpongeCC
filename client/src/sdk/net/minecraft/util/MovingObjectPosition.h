#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/entity/Entity.h"
#include "sdk/net/minecraft/util/Vec3.h"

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

  // new MovingObjectPosition(entity, hitVec), a local ref on the current thread's env
  static MovingObjectPosition Create(Entity entity, Vec3 hitVec)
  {
    CMethodID initM = Sponge::Java::mapper->GetMethodID("MovingObjectPosition", "initEntity");
    if (!initM.methodId || !initM.clazz)
      return MovingObjectPosition();

    return MovingObjectPosition(Sponge::Java::Env()->NewObject(initM.clazz, initM.methodId, entity.GetInstance(), hitVec.GetInstance()));
  }

  jobject GetInstance() { return m_instance; }

  bool IsTypeOfBlock()
  {
    if (this->GetInstance() == nullptr)
      return false;

    // typeOfHit and BLOCK are enum constants (objects), compare them by identity
    CFieldID typeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition", "typeOfHit");
    jobject type = Sponge::Java::mapper->GetField<jobject>(typeF, this->GetInstance());

    CFieldID blockTypeF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK");
    jobject blockType = Sponge::Java::mapper->GetField<jobject>(blockTypeF);

    return type && blockType && Sponge::Java::Env()->IsSameObject(type, blockType);
  }

  Vec3 GetHitVec()
  {
    if (this->GetInstance() == nullptr)
      return Vec3();

    CFieldID hitVecF = Sponge::Java::mapper->GetFieldID("MovingObjectPosition", "hitVec");
    return Vec3(Sponge::Java::mapper->GetField<jobject>(hitVecF, this->GetInstance()));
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
  jobject m_instance = nullptr;
};