#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "util/geometry.h"

class FloatBuffer
{
public:
  FloatBuffer(jobject instance)
  {
    m_instance = instance;

    jclass clazz = Sponge::Java::GetClass("java/nio/FloatBuffer");
    jmethodID methodId = Sponge::Java::env->GetMethodID(clazz, "get", "(I)F");
    getId = CMethodID(methodId, false, clazz);

    Sponge::Java::env->DeleteLocalRef(clazz);
  }

  jobject GetInstance() { return m_instance; }

  Matrix4 GetMatrix()
  {
    Matrix4 m;
    for (int row = 0; row < 4; row++)
    {
      for (int col = 0; col < 4; col++)
      {
        m.m[row][col] = Sponge::Java::mapper->CallMethod<float>(getId, this->GetInstance(), row * 4 + col);
      }
    }

    return m;
  }

private:
  jobject m_instance;
  CMethodID getId;
};