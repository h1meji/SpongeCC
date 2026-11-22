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

    CMethodID getHealthM = Sponge::Java::mapper->GetMethodID("EntityLivingBase", "getHealth");
    return Sponge::Java::mapper->CallMethod<float>(getHealthM, this->GetInstance());
  }

  float GetMaxHealth()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CMethodID getMaxHealthM = Sponge::Java::mapper->GetMethodID("EntityLivingBase", "getMaxHealth");
    return Sponge::Java::mapper->CallMethod<float>(getMaxHealthM, this->GetInstance());
  }

  float GetRenderYawOffset()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID renderYawOffsetF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "renderYawOffset");
    return Sponge::Java::mapper->GetField<float>(renderYawOffsetF, this->GetInstance());
  }

  float GetPrevRenderYawOffset()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevRenderYawOffsetF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevRenderYawOffset");
    return Sponge::Java::mapper->GetField<float>(prevRenderYawOffsetF, this->GetInstance());
  }

  float GetRotationYawHead()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID rotationYawHeadF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "rotationYawHead");
    return Sponge::Java::mapper->GetField<float>(rotationYawHeadF, this->GetInstance());
  }

  float GetPrevRotationYawHead()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevRotationYawHeadF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevRotationYawHead");
    return Sponge::Java::mapper->GetField<float>(prevRotationYawHeadF, this->GetInstance());
  }

  void SetRenderYawOffset(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID renderYawOffsetF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "renderYawOffset");
    Sponge::Java::mapper->SetField<float>(renderYawOffsetF, value, this->GetInstance());
  }

  void SetPrevRenderYawOffset(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID prevRenderYawOffsetF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevRenderYawOffset");
    Sponge::Java::mapper->SetField<float>(prevRenderYawOffsetF, value, this->GetInstance());
  }

  void SetRotationYawHead(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID rotationYawHeadF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "rotationYawHead");
    Sponge::Java::mapper->SetField<float>(rotationYawHeadF, value, this->GetInstance());
  }

  void SetPrevRotationYawHead(float value)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID prevRotationYawHeadF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevRotationYawHead");
    Sponge::Java::mapper->SetField<float>(prevRotationYawHeadF, value, this->GetInstance());
  }

  float GetLimbSwing()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID limbSwingF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "limbSwing");
    return Sponge::Java::mapper->GetField<float>(limbSwingF, this->GetInstance());
  }

  float GetLimbSwingAmount()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID limbSwingAmountF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "limbSwingAmount");
    return Sponge::Java::mapper->GetField<float>(limbSwingAmountF, this->GetInstance());
  }

  float GetPrevLimbSwingAmount()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevLimbSwingAmountF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevLimbSwingAmount");
    return Sponge::Java::mapper->GetField<float>(prevLimbSwingAmountF, this->GetInstance());
  }

  int GetHurtTime()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    CFieldID hurtTimeF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "hurtTime");
    return Sponge::Java::mapper->GetField<int>(hurtTimeF, this->GetInstance());
  }

  float GetSwingProgress()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID swingProgressF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "swingProgress");
    return Sponge::Java::mapper->GetField<float>(swingProgressF, this->GetInstance());
  }

  float GetPrevSwingProgress()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevSwingProgressF = Sponge::Java::mapper->GetFieldID("EntityLivingBase", "prevSwingProgress");
    return Sponge::Java::mapper->GetField<float>(prevSwingProgressF, this->GetInstance());
  }
};