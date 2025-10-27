#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/util/MovingObjectPosition.h"
#include "sdk/net/minecraft/client/renderer/entity/RenderManager.h"
#include "sdk/net/minecraft/client/entity/EntityPlayerSP.h"

class Minecraft
{
public:
  Minecraft()
  {
    CFieldID theMinecraftF = Sponge::Java::mapper->GetFieldID("Minecraft", "theMinecraft");
    m_instance = Sponge::Java::mapper->GetField<jobject>(theMinecraftF, nullptr);
    LOG_INFO("Minecraft instance: %p", m_instance);
  }

  ~Minecraft()
  {
  }

  jobject GetInstance() { return m_instance; }

  void ClickMouse()
  {
    CMethodID clickMouseM = Sponge::Java::mapper->GetMethodID("Minecraft", "clickMouse");
    Sponge::Java::mapper->CallMethod<void>(clickMouseM, m_instance);
  }

  void SetRightClickDelayTimer(int val)
  {
    CFieldID rightClickDelayTimerF = Sponge::Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
    Sponge::Java::mapper->SetField<int>(rightClickDelayTimerF, val, m_instance);
  }

  int GetRightClickDelayTimer()
  {
    CFieldID rightClickDelayTimerF = Sponge::Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
    return Sponge::Java::mapper->GetField<int>(rightClickDelayTimerF, m_instance);
  }

  bool IsInGui()
  {
    CFieldID currentScreenF = Sponge::Java::mapper->GetFieldID("Minecraft", "currentScreen");
    return Sponge::Java::mapper->GetField<jobject>(currentScreenF, m_instance) != nullptr;
  }

  bool IsInInventory()
  {
    jclass guiInventoryClass = Sponge::Java::mapper->GetClass("GuiInventory");
    CFieldID currentScreenF = Sponge::Java::mapper->GetFieldID("Minecraft", "currentScreen");
    return Sponge::Java::env->IsInstanceOf(Sponge::Java::mapper->GetField<jobject>(currentScreenF, m_instance), guiInventoryClass);
  }

  MovingObjectPosition* GetMovingObjectPosition()
  {
    if (movingObjectPosition == nullptr || movingObjectPosition->GetInstance() == nullptr)
    {
      CFieldID objectMouseOverF = Sponge::Java::mapper->GetFieldID("Minecraft", "objectMouseOver");
      jobject obj = Sponge::Java::mapper->GetField<jobject>(objectMouseOverF, m_instance);
      movingObjectPosition = std::make_unique<MovingObjectPosition>(obj);
    }
    return movingObjectPosition.get();
  }

  RenderManager* GetRenderManager()
  {
    if (renderManager == nullptr || renderManager->GetInstance() == nullptr)
    {
      CFieldID renderManagerF = Sponge::Java::mapper->GetFieldID("Minecraft", "renderManager");
      jobject obj = Sponge::Java::mapper->GetField<jobject>(renderManagerF, m_instance);
      renderManager = std::make_unique<RenderManager>(obj);
    }
    return renderManager.get();
  }

  EntityPlayerSP* GetThePlayer()
  {
    if (thePlayer == nullptr || thePlayer->GetInstance() == nullptr)
    {
      CFieldID thePlayerF = Sponge::Java::mapper->GetFieldID("Minecraft", "thePlayer");
      jobject obj = Sponge::Java::mapper->GetField<jobject>(thePlayerF, m_instance);
      thePlayer = std::make_unique<EntityPlayerSP>(obj);
    }
    return thePlayer.get();
  }

private:
  jobject m_instance;

  std::unique_ptr<MovingObjectPosition> movingObjectPosition;
  std::unique_ptr<RenderManager> renderManager;
  std::unique_ptr<EntityPlayerSP> thePlayer;
};