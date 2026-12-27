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

  float GetRenderYawOffset()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField renderYawOffsetF{"EntityLivingBase", "renderYawOffset"};
    return Sponge::Java::mapper->GetField<float>(renderYawOffsetF, this->GetInstance());
  }

  float GetPrevRenderYawOffset()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField prevRenderYawOffsetF{"EntityLivingBase", "prevRenderYawOffset"};
    return Sponge::Java::mapper->GetField<float>(prevRenderYawOffsetF, this->GetInstance());
  }

  float GetRotationYawHead()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField rotationYawHeadF{"EntityLivingBase", "rotationYawHead"};
    return Sponge::Java::mapper->GetField<float>(rotationYawHeadF, this->GetInstance());
  }

  float GetPrevRotationYawHead()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField prevRotationYawHeadF{"EntityLivingBase", "prevRotationYawHead"};
    return Sponge::Java::mapper->GetField<float>(prevRotationYawHeadF, this->GetInstance());
  }

  void SetRenderYawOffset(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    static Sponge::Java::LazyField renderYawOffsetF{"EntityLivingBase", "renderYawOffset"};
    Sponge::Java::mapper->SetField<float>(renderYawOffsetF, value, this->GetInstance());
  }

  void SetPrevRenderYawOffset(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    static Sponge::Java::LazyField prevRenderYawOffsetF{"EntityLivingBase", "prevRenderYawOffset"};
    Sponge::Java::mapper->SetField<float>(prevRenderYawOffsetF, value, this->GetInstance());
  }

  void SetRotationYawHead(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    static Sponge::Java::LazyField rotationYawHeadF{"EntityLivingBase", "rotationYawHead"};
    Sponge::Java::mapper->SetField<float>(rotationYawHeadF, value, this->GetInstance());
  }

  void SetPrevRotationYawHead(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    static Sponge::Java::LazyField prevRotationYawHeadF{"EntityLivingBase", "prevRotationYawHead"};
    Sponge::Java::mapper->SetField<float>(prevRotationYawHeadF, value, this->GetInstance());
  }

  float GetLimbSwing()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField limbSwingF{"EntityLivingBase", "limbSwing"};
    return Sponge::Java::mapper->GetField<float>(limbSwingF, this->GetInstance());
  }

  float GetLimbSwingAmount()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField limbSwingAmountF{"EntityLivingBase", "limbSwingAmount"};
    return Sponge::Java::mapper->GetField<float>(limbSwingAmountF, this->GetInstance());
  }

  float GetPrevLimbSwingAmount()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField prevLimbSwingAmountF{"EntityLivingBase", "prevLimbSwingAmount"};
    return Sponge::Java::mapper->GetField<float>(prevLimbSwingAmountF, this->GetInstance());
  }

  int GetHurtTime()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    static Sponge::Java::LazyField hurtTimeF{"EntityLivingBase", "hurtTime"};
    return Sponge::Java::mapper->GetField<int>(hurtTimeF, this->GetInstance());
  }

  float GetSwingProgress()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField swingProgressF{"EntityLivingBase", "swingProgress"};
    return Sponge::Java::mapper->GetField<float>(swingProgressF, this->GetInstance());
  }

  float GetPrevSwingProgress()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField prevSwingProgressF{"EntityLivingBase", "prevSwingProgress"};
    return Sponge::Java::mapper->GetField<float>(prevSwingProgressF, this->GetInstance());
  }
};