#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "util/geometry.h"

class Entity
{
public:
  Entity() {}
  Entity(jobject instance) : m_instance(instance)
  {
    if (instance != nullptr)
    {
      m_instance = Sponge::Java::env->NewGlobalRef(instance);
      Sponge::Java::env->DeleteLocalRef(instance);
    }
  }

  ~Entity()
  {
    if (m_instance != nullptr)
    {
      Sponge::Java::env->DeleteGlobalRef(m_instance);
      m_instance = nullptr;
    }
  }

  jobject GetInstance() { return m_instance; }

  float GetEyeHeight()
  {
    if (m_instance == nullptr)
      return 0.f;

    CMethodID getEyeHeightM = Sponge::Java::mapper->GetMethodID("Entity", "getEyeHeight");
    return Sponge::Java::mapper->CallMethod<float>(getEyeHeightM, m_instance);
  }

  float GetHeight()
  {
    if (m_instance == nullptr)
      return 0.f;

    CFieldID heightF = Sponge::Java::mapper->GetFieldID("Entity", "height");
    return Sponge::Java::mapper->GetField<float>(heightF, m_instance);
  }

  double GetPosX()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID posXF = Sponge::Java::mapper->GetFieldID("Entity", "posX");
    return Sponge::Java::mapper->GetField<double>(posXF, m_instance);
  }

  double GetPosY()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID posYF = Sponge::Java::mapper->GetFieldID("Entity", "posY");
    return Sponge::Java::mapper->GetField<double>(posYF, m_instance);
  }

  double GetPosZ()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID posZF = Sponge::Java::mapper->GetFieldID("Entity", "posZ");
    return Sponge::Java::mapper->GetField<double>(posZF, m_instance);
  }

  Vector3 GetPosition()
  {
    return Vector3(GetPosX(), GetPosY(), GetPosZ());
  }

  double GetLastTickPosX()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID lastTickPosXF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosX");
    return Sponge::Java::mapper->GetField<double>(lastTickPosXF, m_instance);
  }

  double GetLastTickPosY()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID lastTickPosYF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosY");
    return Sponge::Java::mapper->GetField<double>(lastTickPosYF, m_instance);
  }

  double GetLastTickPosZ()
  {
    if (m_instance == nullptr)
      return 0.;

    CFieldID lastTickPosZF = Sponge::Java::mapper->GetFieldID("Entity", "lastTickPosZ");
    return Sponge::Java::mapper->GetField<double>(lastTickPosZF, m_instance);
  }

  Vector3 GetLastTickPosition()
  {
    return Vector3(GetLastTickPosX(), GetLastTickPosY(), GetLastTickPosZ());
  }

protected:
  jobject m_instance;
};