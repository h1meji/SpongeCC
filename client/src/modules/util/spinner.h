#pragma once

#include <chrono>
#include <cmath>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/sdk.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "util/logger.h"
#include "config/settings.h"
#include "gui/components.h"
#include "java/hook/javaHook.h"
#include "notification/notification.h"

// Hooks RenderManager.doRenderEntity(Entity, DDDFFZ)Z. When the local player is about to be drawn,
// its body and head yaw are swapped for a spinning angle, the original render runs, then the real values
// are put back. The camera only uses rotationYaw / rotationPitch, which are never touched here, so this
// part is purely visual (third person / F5).
//
// With ServerSide on, EntityPlayerSP.onUpdateWalkingPlayer()V is hooked too. That's the once-per-tick call
// that sends the movement/rotation packet, so rotationYaw is swapped for the spin angle only for the duration
// of that call and restored right after: the server (and everyone else) sees you spin, your camera doesn't.
//
// Both hooks run on the game thread; the SDK is safe to use there (JavaHook points it at that thread's env).
class Spinner : public ModuleBase
{
public:
  void Update()
  {
    if (!m_installed)
      Install();
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::SliderFloat("Speed", &Sponge::Settings::Spinner::Speed, 30.f, 2000.f, "%.0f deg/s");
    Sponge::Gui::Components::Checkbox("Reverse", &Sponge::Settings::Spinner::Reverse);
    Sponge::Gui::Components::Checkbox("Spin Head", &Sponge::Settings::Spinner::SpinHead);
    Sponge::Gui::Components::Checkbox("Server Side", &Sponge::Settings::Spinner::ServerSide);
  }

  bool IsEnabled() { return Sponge::Settings::Spinner::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::Spinner::Enabled = v; }
  bool Toggle()
  {
    SetEnabled(!Sponge::Settings::Spinner::Enabled);
    return Sponge::Settings::Spinner::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::Spinner::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::Spinner::Key; }

private:
  std::string m_name = "Spinner";
  std::string m_description = "Spins your player model around without moving your camera, optionally server side so others see it too.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;

  // The hooks stay installed until the client detaches (JavaHook::Shutdown), they do nothing while disabled.
  bool m_installed = false;

  // Visual angle, advanced by real elapsed time so it's smooth at any FPS (game thread only)
  float m_angle = 0.f;
  std::chrono::steady_clock::time_point m_lastFrame = std::chrono::steady_clock::now();

  // Angle sent to the server, advanced once per tick (game thread only)
  float m_serverAngle = 0.f;

  static float SignedSpeed()
  {
    return Sponge::Settings::Spinner::Speed * (Sponge::Settings::Spinner::Reverse ? -1.f : 1.f);
  }

  // Hooks a mapped method, runs `body` inside a local frame and clears anything it throws
  template <typename F>
  static int HookMapped(const char *className, const char *methodName, F body)
  {
    JNIMapper *m = Sponge::Java::mapper.get();
    std::string error;
    int handle = Sponge::JavaHook::Hook(
        m->GetClassPath(className),
        m->GetMethodName(className, methodName),
        m->GetMethodDescriptor(className, methodName),
        [body](Sponge::JavaHook::CallContext &ctx)
        {
          if (!Sponge::Settings::Spinner::Enabled || ctx.env->PushLocalFrame(32) != 0)
            return;
          body(ctx);
          if (ctx.env->ExceptionCheck())
            ctx.env->ExceptionClear();
          ctx.env->PopLocalFrame(nullptr);
        },
        &error);

    if (!handle)
      LOG_ERROR("Spinner: failed to hook %s.%s: %s", className, methodName, error.c_str());
    return handle;
  }

  void Install()
  {
    m_installed = true;

    if (!HookMapped("RenderManager", "doRenderEntity", [this](Sponge::JavaHook::CallContext &ctx) { RenderSpinning(ctx); }))
    {
      Sponge::Notification::AddNotification("SPINNER: FAILED TO HOOK, MODULE WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
      return;
    }

    // If this one fails the visual spin still works
    if (!HookMapped("EntityPlayerSP", "onUpdateWalkingPlayer", [this](Sponge::JavaHook::CallContext &ctx) { SendSpinning(ctx); }))
      Sponge::Notification::AddNotification("SPINNER: SERVER SIDE HOOK FAILED, ONLY VISUAL SPIN WILL WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
  }

  // Leaves the render alone unless the entity is the local player.
  void RenderSpinning(Sponge::JavaHook::CallContext &ctx)
  {
    jobject entity = ctx.Arg<jobject>(0);
    EntityPlayerSP player = Sponge::SDK::minecraft->GetThePlayer();
    if (!entity || !player.GetInstance() || !ctx.env->IsSameObject(entity, player.GetInstance()))
      return;

    // The inventory screen draws the player through the same path, keep that preview normal
    if (Sponge::SDK::minecraft->IsInInventory())
      return;

    // Several renders per frame (shadows, etc.) see almost the same angle
    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - m_lastFrame).count();
    m_lastFrame = now;
    if (dt > 0.25f) // first frame after enabling / a hitch, don't jump
      dt = 0.f;
    m_angle = std::fmod(m_angle + SignedSpeed() * dt, 360.f);

    float oldBody = player.GetRenderYawOffset();
    float oldPrevBody = player.GetPrevRenderYawOffset();
    float oldHead = player.GetRotationYawHead();
    float oldPrevHead = player.GetPrevRotationYawHead();

    // Same value for current and prev so the renderer's partialTicks interpolation doesn't fight us.
    // The head is drawn relative to the body, so with SpinHead off the head keeps its real yaw.
    player.SetRenderYawOffset(m_angle);
    player.SetPrevRenderYawOffset(m_angle);
    if (Sponge::Settings::Spinner::SpinHead)
    {
      player.SetRotationYawHead(m_angle);
      player.SetPrevRotationYawHead(m_angle);
    }

    jvalue result = ctx.CallOriginal();
    // JNI calls aren't allowed with an exception pending, and the fields must still be restored
    bool threw = ctx.env->ExceptionCheck();
    if (threw)
      ctx.env->ExceptionClear();

    player.SetRenderYawOffset(oldBody);
    player.SetPrevRenderYawOffset(oldPrevBody);
    player.SetRotationYawHead(oldHead);
    player.SetPrevRotationYawHead(oldPrevHead);

    // Already rendered, don't let the original run a second time
    if (threw)
      ctx.Cancel();
    else
      ctx.SetReturnValue(result);
  }

  // Once per tick for the local player.
  void SendSpinning(Sponge::JavaHook::CallContext &ctx)
  {
    if (!Sponge::Settings::Spinner::ServerSide || !ctx.self)
      return;

    m_serverAngle = std::fmod(m_serverAngle + SignedSpeed() / 20.f, 360.f); // 20 ticks per second

    EntityPlayerSP player(ctx.self);
    float realYaw = player.GetYaw();
    player.SetYaw(m_serverAngle);

    ctx.CallOriginal();
    if (ctx.env->ExceptionCheck())
      ctx.env->ExceptionClear();

    player.SetYaw(realYaw);

    // Already ran it with the spun yaw, don't run it again
    ctx.Cancel();
  }
};
