#pragma once

#include <jni/jni.h>

#include "java/java.h"

namespace Sponge
{
  class Minecraft
  {
  public:
    Minecraft()
    {
      CFieldID theMinecraftF = Java::mapper->GetFieldID("Minecraft", "theMinecraft");
      instance = Java::mapper->GetField<jobject>(theMinecraftF, nullptr);
    }

    ~Minecraft()
    {
      Java::env->DeleteLocalRef(instance);
    }

    jobject GetInstance() { return instance; }

    void ClickMouse()
    {
      CMethodID clickMouseM = Java::mapper->GetMethodID("Minecraft", "clickMouse");
      Java::mapper->CallMethod<void>(clickMouseM, instance);
    }

    void SetRightClickDelayTimer(int val)
    {
      CFieldID rightClickDelayTimerF = Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
      Java::mapper->SetField<int>(rightClickDelayTimerF, val, instance);
    }

    int GetRightClickDelayTimer()
    {
      CFieldID rightClickDelayTimerF = Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
      return Java::mapper->GetField<int>(rightClickDelayTimerF, instance);
    }

  private:
    jobject instance;
  };
}