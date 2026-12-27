#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/Entity.h"

class EntityLivingBase : public Entity
{
public:
  EntityLivingBase() : Entity() {}
  EntityLivingBase(jobject instance) : Entity(instance) {}

  float GetHealth()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyMethod getHealthM{"EntityLivingBase", "getHealth"};
    return Sponge::Java::mapper->CallMethod<float>(getHealthM, this->GetInstance());
  }

  float GetMaxHealth()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyMethod getMaxHealthM{"EntityLivingBase", "getMaxHealth"};
    return Sponge::Java::mapper->CallMethod<float>(getMaxHealthM, this->GetInstance());
  }
};