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
    CFieldID modelviewId = Sponge::Java::mapper->GetFieldID("ActiveRenderInfo", "MODELVIEW");
    jobject modelview = Sponge::Java::mapper->GetField<jobject>(modelviewId, nullptr);
    FloatBuffer floatBuffer = FloatBuffer::FloatBuffer(modelview);
    Matrix4 matrix = floatBuffer.GetMatrix();

    return matrix;
  }

  static Matrix4 GetProjection()
  {
    CFieldID projectionId = Sponge::Java::mapper->GetFieldID("ActiveRenderInfo", "PROJECTION");
    jobject projection = Sponge::Java::mapper->GetField<jobject>(projectionId, nullptr);
    FloatBuffer floatBuffer = FloatBuffer::FloatBuffer(projection);
    Matrix4 matrix = floatBuffer.GetMatrix();

    return matrix;
  }
};