#pragma once

#include <atomic>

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

  // The game only ever creates one instance, so it's kept as a global ref once it exists
  jobject GetInstance()
  {
    if (!m_instance)
    {
      static Sponge::Java::LazyField theMinecraftF{"Minecraft", "theMinecraft"};
      m_instance = Sponge::Java::KeepRef(Sponge::Java::mapper->GetField<jobject>(theMinecraftF, nullptr));
    }
    return m_instance;
  }

  void ClickMouse()
  {
    static Sponge::Java::LazyMethod clickMouseM{"Minecraft", "clickMouse"};
    Sponge::Java::mapper->CallMethod<void>(clickMouseM, this->GetInstance());
  }

  void SetRightClickDelayTimer(int val)
  {
    static Sponge::Java::LazyField rightClickDelayTimerF{"Minecraft", "rightClickDelayTimer"};
    Sponge::Java::mapper->SetField<int>(rightClickDelayTimerF, val, this->GetInstance());
  }

  int GetRightClickDelayTimer()
  {
    static Sponge::Java::LazyField rightClickDelayTimerF{"Minecraft", "rightClickDelayTimer"};
    return Sponge::Java::mapper->GetField<int>(rightClickDelayTimerF, this->GetInstance());
  }

  bool IsInGui()
  {
    static Sponge::Java::LazyField currentScreenF{"Minecraft", "currentScreen"};
    return Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance()) != nullptr;
  }

  bool IsInInventory()
  {
    // null until the inventory was opened once, the class only gets loaded then
    static std::atomic<jclass> guiInventoryClass{nullptr};
    if (!guiInventoryClass)
      guiInventoryClass = Sponge::Java::mapper->GetClass("GuiInventory");
    if (!guiInventoryClass)
      return false;

    static Sponge::Java::LazyField currentScreenF{"Minecraft", "currentScreen"};
    jobject currentScreen = Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance());
    return currentScreen && Sponge::Java::Env()->IsInstanceOf(currentScreen, guiInventoryClass);
  }

  bool IsInPolyPlusLobbyScreen()
  {
    // null when PolyPlus isn't installed or the screen isn't loaded yet
    static PolyPlus::LazyClass s_lobbyScreenClass{"org/polyfrost/polyplus/client/gui/PolyPlusLobbyScreen"};
    jclass lobbyScreenClass = s_lobbyScreenClass.Get();
    if (!lobbyScreenClass)
      return false;

    static Sponge::Java::LazyField currentScreenF{"Minecraft", "currentScreen"};
    jobject currentScreen = Sponge::Java::mapper->GetField<jobject>(currentScreenF, this->GetInstance());
    return currentScreen && Sponge::Java::Env()->IsInstanceOf(currentScreen, lobbyScreenClass);
  }

  MovingObjectPosition GetMovingObjectPosition()
  {
    static Sponge::Java::LazyField objectMouseOverF{"Minecraft", "objectMouseOver"};
    jobject objectMouseOverObj = Sponge::Java::mapper->GetField<jobject>(objectMouseOverF, this->GetInstance());
    return MovingObjectPosition(objectMouseOverObj);
  }

  void SetMovingObjectPosition(MovingObjectPosition mop)
  {
    static Sponge::Java::LazyField objectMouseOverF{"Minecraft", "objectMouseOver"};
    Sponge::Java::mapper->SetField<jobject>(objectMouseOverF, mop.GetInstance(), this->GetInstance());
  }

  RenderManager GetRenderManager()
  {
    static Sponge::Java::LazyField renderManagerF{"Minecraft", "renderManager"};
    jobject renderManagerObj = Sponge::Java::mapper->GetField<jobject>(renderManagerF, this->GetInstance());
    return RenderManager(renderManagerObj);
  }

  EntityPlayerSP GetThePlayer()
  {
    static Sponge::Java::LazyField thePlayerF{"Minecraft", "thePlayer"};
    jobject thePlayerObj = Sponge::Java::mapper->GetField<jobject>(thePlayerF, this->GetInstance());
    return EntityPlayerSP(thePlayerObj);
  }

  WorldClient GetTheWorld()
  {
    static Sponge::Java::LazyField theWorldF{"Minecraft", "theWorld"};
    jobject theWorldObj = Sponge::Java::mapper->GetField<jobject>(theWorldF, this->GetInstance());
    return WorldClient(theWorldObj);
  }

  Timer GetTimer()
  {
    static Sponge::Java::LazyField timerF{"Minecraft", "timer"};
    jobject timerObj = Sponge::Java::mapper->GetField<jobject>(timerF, this->GetInstance());
    return Timer(timerObj);
  }

  int GetFPS()
  {
    static Sponge::Java::LazyMethod getDebugFPSM{"Minecraft", "getDebugFPS"};
    return Sponge::Java::mapper->CallMethod<int>(getDebugFPSM, nullptr);
  }

  Session GetSession()
  {
    static Sponge::Java::LazyMethod getSessionM{"Minecraft", "getSession"};
    jobject sessionObj = Sponge::Java::mapper->CallMethod<jobject>(getSessionM, this->GetInstance());
    return Session(sessionObj);
  }

  GameSettings GetGameSettings()
  {
    static Sponge::Java::LazyField gameSettingsF{"Minecraft", "gameSettings"};
    jobject gameSettingsObj = Sponge::Java::mapper->GetField<jobject>(gameSettingsF, this->GetInstance());
    return GameSettings(gameSettingsObj);
  }

private:
  std::atomic<jobject> m_instance{nullptr};
};