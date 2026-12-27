#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "util/geometry.h"
#include "sdk/java/nio/FloatBuffer.h"

class ActiveRenderInfo
{
public:
  static Matrix4 GetModelView()
  {
    static Sponge::Java::LazyField modelviewId{"ActiveRenderInfo", "MODELVIEW"};
    jobject modelview = Sponge::Java::mapper->GetField<jobject>(modelviewId, nullptr);
    FloatBuffer floatBuffer = FloatBuffer(modelview);
    Matrix4 matrix = floatBuffer.GetMatrix();

    return matrix;
  }

  static Matrix4 GetProjection()
  {
    static Sponge::Java::LazyField projectionId{"ActiveRenderInfo", "PROJECTION"};
    jobject projection = Sponge::Java::mapper->GetField<jobject>(projectionId, nullptr);
    FloatBuffer floatBuffer = FloatBuffer(projection);
    Matrix4 matrix = floatBuffer.GetMatrix();

    return matrix;
  }
};