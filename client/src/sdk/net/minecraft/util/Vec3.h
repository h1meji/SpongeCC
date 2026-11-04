#pragma once

#include <jni/jni.h>

#include "java/java.h"

class Vec3
{
public:
  Vec3() {}
  Vec3(jobject instance) : m_instance(instance)
  {
  }

  // new Vec3(x, y, z), a local ref on the current thread's env
  static Vec3 Create(double x, double y, double z)
  {
    CMethodID initM = Sponge::Java::mapper->GetMethodID("Vec3", "init");
    if (!initM.methodId || !initM.clazz)
      return Vec3();

    return Vec3(Sponge::Java::Env()->NewObject(initM.clazz, initM.methodId, x, y, z));
  }

  jobject GetInstance() { return m_instance; }

  double GetX()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID xCoordF = Sponge::Java::mapper->GetFieldID("Vec3", "xCoord");
    return Sponge::Java::mapper->GetField<double>(xCoordF, this->GetInstance());
  }

  double GetY()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID yCoordF = Sponge::Java::mapper->GetFieldID("Vec3", "yCoord");
    return Sponge::Java::mapper->GetField<double>(yCoordF, this->GetInstance());
  }

  double GetZ()
  {
    if (this->GetInstance() == nullptr)
      return 0.;

    CFieldID zCoordF = Sponge::Java::mapper->GetFieldID("Vec3", "zCoord");
    return Sponge::Java::mapper->GetField<double>(zCoordF, this->GetInstance());
  }

private:
  jobject m_instance = nullptr;
};
