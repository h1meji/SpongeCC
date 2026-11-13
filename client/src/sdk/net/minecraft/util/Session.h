#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/java/lang/String.h"

class Session
{
public:
  Session() {}
  Session(jobject instance) : m_instance(instance)
  {
  }

  ~Session()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::string GetUsername()
  {
    if (this->GetInstance() == nullptr)
      return "";

    CMethodID getUsernameM = Sponge::Java::mapper->GetMethodID("Session", "getUsername");
    return String(Sponge::Java::mapper->CallMethod<jobject>(getUsernameM, this->GetInstance())).ToString();
  }

private:
  jobject m_instance = nullptr;
};