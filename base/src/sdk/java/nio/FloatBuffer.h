#pragma once

#include <jni/jni.h>
#include <chrono>
#include <cstring>
#include <mutex>

#include "java/java.h"
#include "util/geometry.h"
#include "util/logger.h"

class FloatBuffer
{
public:
  FloatBuffer(jobject instance)
      : m_instance(instance)
  {
    EnsureInitialized();
  }

  jobject GetInstance() { return m_instance; }

  Matrix4 GetMatrix()
  {
    Matrix4 m;
    if (!m_instance)
      return m;

    JNIEnv *env = Sponge::Java::env;
    void *directAddress = env->GetDirectBufferAddress(m_instance);
    if (directAddress)
    {
      std::memcpy(&m.m[0][0], directAddress, sizeof(m.m));
      return m;
    }

    if (s_hasArrayId.methodId && Sponge::Java::mapper->CallMethod<bool>(s_hasArrayId, this->GetInstance()))
    {
      jint offset = s_arrayOffsetId.methodId ? Sponge::Java::mapper->CallMethod<int>(s_arrayOffsetId, this->GetInstance()) : 0;
      jfloatArray array = static_cast<jfloatArray>(Sponge::Java::mapper->CallMethod<jobject>(s_arrayId, this->GetInstance()));

      if (array)
      {
        jsize length = env->GetArrayLength(array);
        if (offset >= 0 && offset + 16 <= length)
        {
          env->GetFloatArrayRegion(array, offset, 16, &m.m[0][0]);
          env->DeleteLocalRef(array);
          return m;
        }
        env->DeleteLocalRef(array);
      }
    }

    for (int row = 0; row < 4; row++)
    {
      for (int col = 0; col < 4; col++)
      {
        m.m[row][col] = Sponge::Java::mapper->CallMethod<float>(s_getId, this->GetInstance(), row * 4 + col);
      }
    }

    return m;
  }

private:
  static void EnsureInitialized()
  {
    static std::once_flag initFlag;
    std::call_once(initFlag, []()
                   {
      JNIEnv *env = Sponge::Java::env;
      jclass localClazz = Sponge::Java::GetClass("java/nio/FloatBuffer");
      s_class = static_cast<jclass>(env->NewGlobalRef(localClazz));
      env->DeleteLocalRef(localClazz);

      jmethodID getMethodId = env->GetMethodID(s_class, "get", "(I)F");
      s_getId = CMethodID(getMethodId, false, s_class);

      jmethodID hasArrayMethodId = env->GetMethodID(s_class, "hasArray", "()Z");
      s_hasArrayId = CMethodID(hasArrayMethodId, false, s_class);

      jmethodID arrayMethodId = env->GetMethodID(s_class, "array", "()[F");
      s_arrayId = CMethodID(arrayMethodId, false, s_class);

      jmethodID arrayOffsetMethodId = env->GetMethodID(s_class, "arrayOffset", "()I");
      s_arrayOffsetId = CMethodID(arrayOffsetMethodId, false, s_class); });
  }

  jobject m_instance;

  inline static jclass s_class = nullptr;
  inline static CMethodID s_getId;
  inline static CMethodID s_hasArrayId;
  inline static CMethodID s_arrayId;
  inline static CMethodID s_arrayOffsetId;
};