#pragma once

#include <jni/jni.h>

#include "java/java.h"

class Timer
{
public:
  Timer() {}
  Timer(jobject instance) : m_instance(instance)
  {
  }

  ~Timer()
  {
  }

  jobject GetInstance() { return m_instance; }

  float GetRenderPartialTicks()
  {
    if (this->GetInstance() == nullptr)
      return 0.f;

    CFieldID rptF = Sponge::Java::mapper->GetFieldID("Timer", "renderPartialTicks");
    float rpt = Sponge::Java::mapper->GetField<float>(rptF, this->GetInstance());

    return rpt;
  }

private:
  jobject m_instance = nullptr;
};