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
    static Sponge::Java::LazyMethod translateToLocalM{"StatCollector", "translateToLocal"};
    return String(Sponge::Java::mapper->CallMethod<jobject>(translateToLocalM, nullptr, String(key).GetInstance())).ToString();
  }
};
