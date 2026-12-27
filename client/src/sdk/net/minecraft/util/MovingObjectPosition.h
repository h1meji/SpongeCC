#pragma once

#include <atomic>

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
    static Sponge::Java::LazyMethod init{"MovingObjectPosition", "initEntity"};
    CMethodID initM = init;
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

  Vec3 GetHitVec()
  {
    if (this->GetInstance() == nullptr)
      return Vec3();

    static Sponge::Java::LazyField hitVecF{"MovingObjectPosition", "hitVec"};
    return Vec3(Sponge::Java::mapper->GetField<jobject>(hitVecF, this->GetInstance()));
  }

  Entity GetEntityHit()
  {
    if (this->GetInstance() == nullptr)
      return Entity();

    static Sponge::Java::LazyField entityF{"MovingObjectPosition", "entityHit"};
    jobject entity = Sponge::Java::mapper->GetField<jobject>(entityF, this->GetInstance());

    return Entity(entity);
  }

private:
  jobject m_instance = nullptr;
};