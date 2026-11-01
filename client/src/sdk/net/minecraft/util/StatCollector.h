#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/java/lang/String.h"

class StatCollector
{
public:
  StatCollector() {}

  static std::string TranslateToLocal(std::string key)
  {
    CMethodID translateToLocalM = Sponge::Java::mapper->GetMethodID("StatCollector", "translateToLocal");
    return String(Sponge::Java::mapper->CallMethod<jobject>(translateToLocalM, nullptr, String(key).GetInstance())).ToString();
  }
};
