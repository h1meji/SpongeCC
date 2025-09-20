#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/util/MovingObjectPosition.h"

namespace Sponge
{
  class Minecraft
  {
  public:
    Minecraft()
    {
      CFieldID theMinecraftF = Java::mapper->GetFieldID("Minecraft", "theMinecraft");
      m_instance = Java::mapper->GetField<jobject>(theMinecraftF, nullptr);
      LOG_INFO("Minecraft instance: %p", m_instance);
    }

    ~Minecraft()
    {
    }

    jobject GetInstance() { return m_instance; }

    void ClickMouse()
    {
      CMethodID clickMouseM = Java::mapper->GetMethodID("Minecraft", "clickMouse");
      Java::mapper->CallMethod<void>(clickMouseM, m_instance);
    }

    void SetRightClickDelayTimer(int val)
    {
      CFieldID rightClickDelayTimerF = Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
      Java::mapper->SetField<int>(rightClickDelayTimerF, val, m_instance);
    }

    int GetRightClickDelayTimer()
    {
      CFieldID rightClickDelayTimerF = Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
      return Java::mapper->GetField<int>(rightClickDelayTimerF, m_instance);
    }

    bool IsInGui()
    {
      CFieldID currentScreenF = Java::mapper->GetFieldID("Minecraft", "currentScreen");
      return Java::mapper->GetField<jobject>(currentScreenF, m_instance) != nullptr;
    }

    bool IsInInventory()
    {
      jclass guiInventoryClass = Java::mapper->GetClass("GuiInventory");
      CFieldID currentScreenF = Java::mapper->GetFieldID("Minecraft", "currentScreen");
      return Java::env->IsInstanceOf(Java::mapper->GetField<jobject>(currentScreenF, m_instance), guiInventoryClass);
    }

    MovingObjectPosition GetMovingObjectPosition()
    {
      CFieldID objectMouseOverF = Java::mapper->GetFieldID("Minecraft", "objectMouseOver");
      jobject obj = Java::mapper->GetField<jobject>(objectMouseOverF, m_instance);
      return MovingObjectPosition(obj);
    }

  private:
    jobject m_instance;
  };
}