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
    this->m_instance = (jobject)Sponge::Java::Env()->NewStringUTF(s.c_str());
  }

  ~String()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::string ToString()
  {
    jstring jstr = (jstring)this->m_instance;
    if (!jstr)
      return "";

    const char *nativeStr = Sponge::Java::Env()->GetStringUTFChars(jstr, nullptr);
    std::string result(nativeStr);
    Sponge::Java::Env()->ReleaseStringUTFChars(jstr, nativeStr);
    return result;
  }

private:
  jobject m_instance = nullptr;
};