#pragma once

#include <string>

#include <jni/jni.h>

#include "java/java.h"

class String
{
public:
  String(jobject instance) : m_instance(instance)
  {
  }

  String(std::string s)
  {
    this->m_instance = (jobject)Sponge::Java::env->NewStringUTF(s.c_str());
  }

  ~String()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::string ToString()
  {
    jstring jstr = (jstring)this->m_instance;
    const char *nativeStr = Sponge::Java::env->GetStringUTFChars((jstring)this->m_instance, nullptr);
    Sponge::Java::env->ReleaseStringUTFChars(jstr, nativeStr);
    return std::string(nativeStr);
  }

private:
  jobject m_instance;
};