#pragma once

#include <mutex>
#include <vector>

#include <jni/jni.h>

#include "java/java.h"

class List
{
public:
  List(jobject instance) : m_instance(instance)
  {
    static std::once_flag initFlag;
    std::call_once(initFlag, []()
                   {
      jclass localClazz = Sponge::Java::GetClass("java/util/List");
      s_class = static_cast<jclass>(Sponge::Java::Env()->NewGlobalRef(localClazz));
      Sponge::Java::Env()->DeleteLocalRef(localClazz);

      jmethodID toArrayMethodId = Sponge::Java::Env()->GetMethodID(s_class, "toArray", "()[Ljava/lang/Object;");
      s_toArrayId = CMethodID(toArrayMethodId, false, s_class); });
  }

  jobject GetInstance()
  {
    return m_instance;
  }

  template <typename T>
  std::vector<T> ToVector()
  {
    std::vector<T> v;
    if (!m_instance)
      return v;

    jobjectArray objectArray = static_cast<jobjectArray>(Sponge::Java::mapper->CallMethod<jobject>(s_toArrayId, this->GetInstance()));
    if (objectArray == nullptr) return v;
    
    int arraySize = Sponge::Java::Env()->GetArrayLength(objectArray);

    for (int i = 0; i < arraySize; i++)
    {
      jobject obj = Sponge::Java::Env()->GetObjectArrayElement(objectArray, i);
      if (!obj)
        continue;

      v.emplace_back(obj);
    }

    Sponge::Java::Env()->DeleteLocalRef(objectArray);

    return v;
  }

private:
  jobject m_instance = nullptr;

  inline static jclass s_class;
  inline static CMethodID s_toArrayId;
};