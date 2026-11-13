#pragma once

#include <vector>

#include <jni/jni.h>

#include "java/java.h"

class Array
{
public:
  Array(jobject instance) : m_instance(instance)
  {
  }

  jobject GetInstance()
  {
    return m_instance;
  }

  int Size()
  {
    if (!m_instance)
      return 0;

    return Sponge::Java::Env()->GetArrayLength(static_cast<jobjectArray>(m_instance));
  }

  template <typename T>
  std::vector<T> ToVector()
  {
    std::vector<T> v;
    if (!m_instance)
      return v;

    jobjectArray objectArray = static_cast<jobjectArray>(m_instance);
    int arraySize = Sponge::Java::Env()->GetArrayLength(objectArray);
    v.reserve(arraySize);

    for (int i = 0; i < arraySize; i++)
      v.emplace_back(Sponge::Java::Env()->GetObjectArrayElement(objectArray, i));

    return v;
  }

private:
  jobject m_instance = nullptr;
};
