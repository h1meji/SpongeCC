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

    static Sponge::Java::LazyMethod getEyeHeightM{"Entity", "getEyeHeight"};
    return Sponge::Java::mapper->CallMethod<float>(getEyeHeightM, m_instance);
  }

  float GetHeight()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField heightF{"Entity", "height"};
    return Sponge::Java::mapper->GetField<float>(heightF, m_instance);
  }

  float GetWidth()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    static Sponge::Java::LazyField widthF{"Entity", "width"};
    return Sponge::Java::mapper->GetField<float>(widthF, m_instance);
  }

  double GetPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField posXF{"Entity", "posX"};
    return Sponge::Java::mapper->GetField<double>(posXF, m_instance);
  }

  double GetPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField posYF{"Entity", "posY"};
    return Sponge::Java::mapper->GetField<double>(posYF, m_instance);
  }

  double GetPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField posZF{"Entity", "posZ"};
    return Sponge::Java::mapper->GetField<double>(posZF, m_instance);
  }

  Vector3 GetPosition()
  {
    return Vector3(static_cast<float>(GetPosX()), static_cast<float>(GetPosY()), static_cast<float>(GetPosZ()));
  }

  double GetLastTickPosX()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField lastTickPosXF{"Entity", "lastTickPosX"};
    return Sponge::Java::mapper->GetField<double>(lastTickPosXF, m_instance);
  }

  double GetLastTickPosY()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField lastTickPosYF{"Entity", "lastTickPosY"};
    return Sponge::Java::mapper->GetField<double>(lastTickPosYF, m_instance);
  }

  double GetLastTickPosZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    static Sponge::Java::LazyField lastTickPosZF{"Entity", "lastTickPosZ"};
    return Sponge::Java::mapper->GetField<double>(lastTickPosZF, m_instance);
  }

  Vector3 GetLastTickPosition()
  {
    return Vector3(static_cast<float>(GetLastTickPosX()), static_cast<float>(GetLastTickPosY()), static_cast<float>(GetLastTickPosZ()));
  }

  std::string GetName()
  {
    if (this->GetInstance() == nullptr)
      return "";

    static Sponge::Java::LazyMethod getNameM{"Entity", "getName"};
    return String(Sponge::Java::mapper->CallMethod<jobject>(getNameM, this->GetInstance())).ToString();
  }

protected:
  jobject m_instance = nullptr;
};