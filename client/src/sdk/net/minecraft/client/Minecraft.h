#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/util/MovingObjectPosition.h"
#include "sdk/net/minecraft/client/renderer/entity/RenderManager.h"
#include "sdk/net/minecraft/client/entity/EntityPlayerSP.h"
#include "sdk/net/minecraft/client/multiplayer/WorldClient.h"
#include "sdk/net/minecraft/util/Timer.h"
#include "sdk/net/minecraft/util/Session.h"
#include "sdk/net/minecraft/client/settings/GameSettings.h"
#include "sdk/org/polyfrost/polyplus/PolyPlus.h"

class Minecraft
{
public:
  Minecraft()
  {
    LOG_INFO("Minecraft instance: %p", this->GetInstance());
  }

  ~Minecraft()
  {
  }

  jobject GetInstance()
  {
    CFieldID theMinecraftF = Sponge::Java::mapper->GetFieldID("Minecraft", "theMinecraft");
    return Sponge::Java::mapper->GetField<jobject>(theMinecraftF, nullptr);
  }

  void ClickMouse()
  {
    CMethodID clickMouseM = Sponge::Java::mapper->GetMethodID("Minecraft", "clickMouse");
    Sponge::Java::mapper->CallMethod<void>(clickMouseM, this->GetInstance());
  }

  void SetRightClickDelayTimer(int val)
  {
    CFieldID rightClickDelayTimerF = Sponge::Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
    Sponge::Java::mapper->SetField<int>(rightClickDelayTimerF, val, this->GetInstance());
  }

  int GetRightClickDelayTimer()
  {
    CFieldID rightClickDelayTimerF = Sponge::Java::mapper->GetFieldID("Minecraft", "rightClickDelayTimer");
    return Sponge::Java::mapper->GetField<int>(rightClickDelayTimerF, this->GetInstance());
  }

  bool IsInGui()
  {
    CFieldID currentScreenF = Sponge::Java::mapper->GetFieldID("Minecraft", "currentScreen");
    return Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance()) != nullptr;
  }

  bool IsInInventory()
  {
    // null until the inventory was opened once, the class only gets loaded then
    jclass guiInventoryClass = Sponge::Java::mapper->GetClass("GuiInventory");
    if (!guiInventoryClass)
      return false;

    CFieldID currentScreenF = Sponge::Java::mapper->GetFieldID("Minecraft", "currentScreen");
    jobject currentScreen = Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance());
    return currentScreen && Sponge::Java::Env()->IsInstanceOf(currentScreen, guiInventoryClass);
  }

  bool IsInPolyPlusLobbyScreen()
  {
    // cached global ref, a miss (PolyPlus not installed / screen not loaded yet) is only retried every 2 seconds
    static PolyPlus::LazyClass s_lobbyScreenClass{"org/polyfrost/polyplus/client/gui/PolyPlusLobbyScreen"};
    jclass lobbyScreenClass = s_lobbyScreenClass.Get();
    if (!lobbyScreenClass)
      return false;

    CFieldID currentScreenF = Sponge::Java::mapper->GetFieldID("Minecraft", "currentScreen");
    jobject currentScreen = Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance());
    return currentScreen && Sponge::Java::Env()->IsInstanceOf(currentScreen, lobbyScreenClass);
  }

  MovingObjectPosition GetMovingObjectPosition()
  {
    CFieldID objectMouseOverF = Sponge::Java::mapper->GetFieldID("Minecraft", "objectMouseOver");
    jobject objectMouseOverObj = Sponge::Java::mapper->GetField<jobject>(objectMouseOverF, this->GetInstance());
    return MovingObjectPosition(objectMouseOverObj);
  }

  void SetMovingObjectPosition(MovingObjectPosition mop)
  {
    CFieldID objectMouseOverF = Sponge::Java::mapper->GetFieldID("Minecraft", "objectMouseOver");
    Sponge::Java::mapper->SetField<jobject>(objectMouseOverF, mop.GetInstance(), this->GetInstance());
  }

  RenderManager GetRenderManager()
  {
    CFieldID renderManagerF = Sponge::Java::mapper->GetFieldID("Minecraft", "renderManager");
    jobject renderManagerObj = Sponge::Java::mapper->GetField<jobject>(renderManagerF, this->GetInstance());
    return RenderManager(renderManagerObj);
  }

  EntityPlayerSP GetThePlayer()
  {
    CFieldID thePlayerF = Sponge::Java::mapper->GetFieldID("Minecraft", "thePlayer");
    jobject thePlayerObj = Sponge::Java::mapper->GetField<jobject>(thePlayerF, this->GetInstance());
    return EntityPlayerSP(thePlayerObj);
  }

  WorldClient GetTheWorld()
  {
    CFieldID theWorldF = Sponge::Java::mapper->GetFieldID("Minecraft", "theWorld");
    jobject theWorldObj = Sponge::Java::mapper->GetField<jobject>(theWorldF, this->GetInstance());
    return WorldClient(theWorldObj);
  }

  Timer GetTimer()
  {
    CFieldID timerF = Sponge::Java::mapper->GetFieldID("Minecraft", "timer");
    jobject timerObj = Sponge::Java::mapper->GetField<jobject>(timerF, this->GetInstance());
    return Timer(timerObj);
  }

  int GetFPS()
  {
    CMethodID getDebugFPSM = Sponge::Java::mapper->GetMethodID("Minecraft", "getDebugFPS");
    return Sponge::Java::mapper->CallMethod<int>(getDebugFPSM, nullptr);
  }

  Session GetSession()
  {
    CMethodID getSessionM = Sponge::Java::mapper->GetMethodID("Minecraft", "getSession");
    jobject sessionObj = Sponge::Java::mapper->CallMethod<jobject>(getSessionM, this->GetInstance());
    return Session(sessionObj);
  }

  GameSettings GetGameSettings()
  {
    CFieldID gameSettingsF = Sponge::Java::mapper->GetFieldID("Minecraft", "gameSettings");
    jobject gameSettingsObj = Sponge::Java::mapper->GetField<jobject>(gameSettingsF, this->GetInstance());
    return GameSettings(gameSettingsObj);
  }
};