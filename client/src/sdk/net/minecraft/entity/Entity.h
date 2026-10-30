#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "util/geometry.h"
#include "sdk/java/lang/String.h"

class Entity
{
public:
  Entity() {}
  Entity(jobject instance) : m_instance(instance)
  {
  }

  ~Entity()
  {
  }

  jobject GetInstance() { return m_instance; }

  float GetEyeHeight()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CMethodID getEyeHeightM = Sponge::Java::mapper->GetMethodID("Entity", "getEyeHeight");
    return Sponge::Java::mapper->CallMethod<float>(getEyeHeightM, this->GetInstance());
  }

  float GetHeight()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID heightF = Sponge::Java::mapper->GetFieldID("Entity", "height");
    return Sponge::Java::mapper->GetField<float>(heightF, this->GetInstance());
  }

  float GetWidth()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID widthF = Sponge::Java::mapper->GetFieldID("Entity", "width");
    return Sponge::Java::mapper->GetField<float>(widthF, this->GetInstance());
  }

  double GetPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID posXF = Sponge::Java::mapper->GetFieldID("Entity", "posX");
    return Sponge::Java::mapper->GetField<double>(posXF, this->GetInstance());
  }

  double GetPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID posYF = Sponge::Java::mapper->GetFieldID("Entity", "posY");
    return Sponge::Java::mapper->GetField<double>(posYF, this->GetInstance());
  }

  double GetPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID posZF = Sponge::Java::mapper->GetFieldID("Entity", "posZ");
    return Sponge::Java::mapper->GetField<double>(posZF, this->GetInstance());
  }

  Vector3 GetPosition()
  {
    return Vector3(static_cast<float>(GetPosX()), static_cast<float>(GetPosY()), static_cast<float>(GetPosZ()));
  }

  double GetLastTickPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID lastTickPosXF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosX");
    return Sponge::Java::mapper->GetField<double>(lastTickPosXF, this->GetInstance());
  }

  double GetLastTickPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID lastTickPosYF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosY");
    return Sponge::Java::mapper->GetField<double>(lastTickPosYF, this->GetInstance());
  }

  double GetLastTickPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID lastTickPosZF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosZ");
    return Sponge::Java::mapper->GetField<double>(lastTickPosZF, this->GetInstance());
  }

  Vector3 GetLastTickPosition()
  {
    return Vector3(static_cast<float>(GetLastTickPosX()), static_cast<float>(GetLastTickPosY()), static_cast<float>(GetLastTickPosZ()));
  }

  std::string GetName()
  {
    if (this->GetInstance() == nullptr)
      return "";

    CMethodID getNameM = Sponge::Java::mapper->GetMethodID("Entity", "getName");
    return String(Sponge::Java::mapper->CallMethod<jobject>(getNameM, this->GetInstance())).ToString();
  }

  float GetYaw()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID rotationYawF = Sponge::Java::mapper->GetFieldID("Entity", "rotationYaw");
    return Sponge::Java::mapper->GetField<float>(rotationYawF, this->GetInstance());
  }

  float GetPitch()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID rotationPitchF = Sponge::Java::mapper->GetFieldID("Entity", "rotationPitch");
    return Sponge::Java::mapper->GetField<float>(rotationPitchF, this->GetInstance());
  }

  float GetPrevYaw()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevRotationYawF = Sponge::Java::mapper->GetFieldID("Entity", "prevRotationYaw");
    return Sponge::Java::mapper->GetField<float>(prevRotationYawF, this->GetInstance());
  }

  float GetPrevPitch()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID prevRotationPitchF = Sponge::Java::mapper->GetFieldID("Entity", "prevRotationPitch");
    return Sponge::Java::mapper->GetField<float>(prevRotationPitchF, this->GetInstance());
  }

  bool IsSneaking()
  {
    if (this->GetInstance() == nullptr)
      return false;

    CMethodID isSneakingM = Sponge::Java::mapper->GetMethodID("Entity", "isSneaking");
    return Sponge::Java::mapper->CallMethod<bool>(isSneakingM, this->GetInstance());
  }

  Vector2 GetAngles()
  {
    return Vector2(GetYaw(), GetPitch());
  }

  void SetYaw(float yaw)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID rotationYawF = Sponge::Java::mapper->GetFieldID("Entity", "rotationYaw");
    Sponge::Java::mapper->SetField<float>(rotationYawF, yaw, this->GetInstance());
  }

  void SetPitch(float pitch)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID rotationPitchF = Sponge::Java::mapper->GetFieldID("Entity", "rotationPitch");
    Sponge::Java::mapper->SetField<float>(rotationPitchF, pitch, this->GetInstance());
  }

  void SetAngles(Vector2 angles)
  {
    SetYaw(angles.x);
    SetPitch(angles.y);
  }

  int GetHurtResistantTime()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    CFieldID hurtResistantTimeF = Sponge::Java::mapper->GetFieldID("Entity", "hurtResistantTime");
    return Sponge::Java::mapper->GetField<int>(hurtResistantTimeF, this->GetInstance());
  }

protected:
  jobject m_instance;
};