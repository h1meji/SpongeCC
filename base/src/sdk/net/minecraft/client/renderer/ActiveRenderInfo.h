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
    using namespace std::chrono;

    auto t0 = high_resolution_clock::now();
    CFieldID modelviewId = Sponge::Java::mapper->GetFieldID("ActiveRenderInfo", "MODELVIEW");
    auto t1 = high_resolution_clock::now();

    jobject modelview = Sponge::Java::mapper->GetField<jobject>(modelviewId, nullptr);
    auto t2 = high_resolution_clock::now();

    Matrix4 matrix = FloatBuffer::FloatBuffer(modelview).GetMatrix();
    auto t3 = high_resolution_clock::now();

    LOG_INFO("[GetModelView] GetFieldID(): %lld ns", duration_cast<nanoseconds>(t1 - t0).count());
    LOG_INFO("[GetModelView] GetField():   %lld ns", duration_cast<nanoseconds>(t2 - t1).count());
    LOG_INFO("[GetModelView] GetMatrix():  %lld ns", duration_cast<nanoseconds>(t3 - t2).count());

    return matrix;
  }

  static Matrix4 GetProjection()
  {
    using namespace std::chrono;

    auto t0 = high_resolution_clock::now();
    CFieldID projectionId = Sponge::Java::mapper->GetFieldID("ActiveRenderInfo", "PROJECTION");
    auto t1 = high_resolution_clock::now();

    jobject projection = Sponge::Java::mapper->GetField<jobject>(projectionId, nullptr);
    auto t2 = high_resolution_clock::now();

    Matrix4 matrix = FloatBuffer::FloatBuffer(projection).GetMatrix();
    auto t3 = high_resolution_clock::now();

    LOG_INFO("[GetProjection] GetFieldID(): %lld ns", duration_cast<nanoseconds>(t1 - t0).count());
    LOG_INFO("[GetProjection] GetField():   %lld ns", duration_cast<nanoseconds>(t2 - t1).count());
    LOG_INFO("[GetProjection] GetMatrix():  %lld ns", duration_cast<nanoseconds>(t3 - t2).count());

    return matrix;
  }
};