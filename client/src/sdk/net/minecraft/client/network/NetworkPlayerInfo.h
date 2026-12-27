#pragma once

#include <jni/jni.h>

#include "java/java.h"

class NetworkPlayerInfo
{
public:
  NetworkPlayerInfo() {}
  NetworkPlayerInfo(jobject instance) : m_instance(instance)
  {
  }

  ~NetworkPlayerInfo()
  {
  }

  jobject GetInstance() { return m_instance; }

  int GetResponseTime()
  {
    if (this->GetInstance() == nullptr)
      return 0;
    
    static Sponge::Java::LazyMethod getResponseTimeM{"NetworkPlayerInfo", "getResponseTime"};
    return Sponge::Java::mapper->CallMethod<int>(getResponseTimeM, this->GetInstance());
  }

private:
  jobject m_instance = nullptr;
};