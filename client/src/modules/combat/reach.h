#pragma once

#include <atomic>
#include <chrono>
#include <cmath>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/sdk.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "util/math.h"
#include "config/settings.h"
#include "gui/components.h"
#include "java/hook/javaHook.h"
#include "notification/notification.h"
#include "modules/settings/weapons.h"

// Hooks EntityRenderer.getMouseOver(F)V: vanilla runs first, then if it didn't find an entity
// we raytrace the players ourselves up to the reach distance and put the hit in Minecraft.objectMouseOver.
// clickMouse() attacks whatever objectMouseOver points at without checking the distance again.
//
// The hook runs on the game thread; the SDK is safe to use there (JavaHook points it at that thread's env).
class Reach : public ModuleBase
{
public:
  void Update()
  {
    if (!m_handle && !m_installFailed)
      Install();

    bool active = Sponge::ClientCache::isInGame && !Sponge::ClientCache::isInGui;

    if (active && Sponge::Settings::Reach::WeaponOnly && !Weapons::IsWeapon(Sponge::ClientCache::handItem.GetItem()))
      active = false;

    if (active && Sponge::Settings::Reach::RequireMousePress && !Sponge::Keys::IsDown(VK_LBUTTON))
      active = false;

    // Reroll the distance and the chance once per game tick
    auto now = std::chrono::steady_clock::now();
    if (now - m_lastRoll >= std::chrono::milliseconds(50))
    {
      m_lastRoll = now;

      auto randomFloat = [](float min, float max)
      {
        float f = (float)rand() / RAND_MAX;
        return min + f * (max - min);
      };

      m_rolled = randomFloat(0.f, 100.f) < Sponge::Settings::Reach::Chance;
      m_reach = randomFloat(Sponge::Settings::Reach::MinReach, Sponge::Settings::Reach::MaxReach);
    }

    m_active = active && m_rolled;
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::RangeFloat("Reach", &Sponge::Settings::Reach::MinReach, &Sponge::Settings::Reach::MaxReach, 3.f, 6.f);
    Sponge::Gui::Components::SliderFloat("Chance", &Sponge::Settings::Reach::Chance, 0.f, 100.f, "%.0f%%");

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Weapon Only", &Sponge::Settings::Reach::WeaponOnly);
    Sponge::Gui::Components::Checkbox("Hit Through Blocks", &Sponge::Settings::Reach::HitThroughBlocks);
    Sponge::Gui::Components::Checkbox("Require Mouse Press", &Sponge::Settings::Reach::RequireMousePress);
  }

  bool IsEnabled() { return Sponge::Settings::Reach::Enabled; }
  void SetEnabled(bool v)
  {
    Sponge::Settings::Reach::Enabled = v;
    if (!v)
      m_active = false;
  }
  bool Toggle()
  {
    SetEnabled(!Sponge::Settings::Reach::Enabled);
    return Sponge::Settings::Reach::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::Reach::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::Reach::Key; }

private:
  std::string m_name = "Reach";
  std::string m_description = "Lets you hit players from further away.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  // The hook stays installed until the client detaches (JavaHook::Shutdown), it does nothing while disabled.
  int m_handle = 0;
  bool m_installFailed = false;

  std::atomic<bool> m_active = false;
  std::atomic<float> m_reach = 3.f;
  bool m_rolled = true;
  std::chrono::steady_clock::time_point m_lastRoll;

  void Install()
  {
    JNIMapper *m = Sponge::Java::mapper.get();

    // Without these the hook can't build a hit, check them up front so a broken mapping is reported
    if (!m->GetMethodID("Vec3", "init").methodId || !m->GetMethodID("MovingObjectPosition", "initEntity").methodId)
    {
      m_installFailed = true;
      LOG_ERROR("Reach: failed to resolve the Vec3 / MovingObjectPosition constructors");
      Sponge::Notification::AddNotification("REACH: MISSING MAPPINGS, MODULE WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
      return;
    }

    std::string error;
    m_handle = Sponge::JavaHook::Hook(
        m->GetClassPath("EntityRenderer"),
        m->GetMethodName("EntityRenderer", "getMouseOver"),
        m->GetMethodDescriptor("EntityRenderer", "getMouseOver"),
        [this](Sponge::JavaHook::CallContext &ctx)
        {
          // Let vanilla do its thing first, then don't run it a second time
          ctx.CallOriginal();
          ctx.Cancel();

          if (ctx.env->ExceptionCheck() || !Sponge::Settings::Reach::Enabled || !m_active)
            return;

          // Room for every player in the world plus a few temporaries, the JVM grows it if needed
          if (ctx.env->PushLocalFrame(128) != 0)
            return;
          ExtendMouseOver(ctx.env, ctx.Arg<float>(0));
          if (ctx.env->ExceptionCheck())
            ctx.env->ExceptionClear();
          ctx.env->PopLocalFrame(nullptr);
        },
        &error);

    if (!m_handle)
    {
      m_installFailed = true;
      LOG_ERROR("Reach: failed to hook getMouseOver: %s", error.c_str());
      Sponge::Notification::AddNotification("REACH: FAILED TO HOOK, MODULE WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
    }
  }

  // Runs on the game thread, inside a local frame.
  void ExtendMouseOver(JNIEnv *env, float partialTicks)
  {
    Minecraft *mc = Sponge::SDK::minecraft.get();

    EntityPlayerSP player = mc->GetThePlayer();
    WorldClient world = mc->GetTheWorld();
    if (!player.GetInstance() || !world.GetInstance())
      return;

    // Vanilla already found an entity
    MovingObjectPosition current = mc->GetMovingObjectPosition();
    if (current.GetEntityHit().GetInstance())
      return;

    // Eye position and look vector, the same way Entity.getPositionEyes / getLook do it
    auto lerp = [partialTicks](double a, double b) { return a + (b - a) * partialTicks; };

    double eyeX = lerp(player.GetLastTickPosX(), player.GetPosX());
    double eyeY = lerp(player.GetLastTickPosY(), player.GetPosY()) + player.GetEyeHeight();
    double eyeZ = lerp(player.GetLastTickPosZ(), player.GetPosZ());

    float yaw = (float)lerp(player.GetPrevYaw(), player.GetYaw());
    float pitch = (float)lerp(player.GetPrevPitch(), player.GetPitch());

    float f = cosf(-yaw * 0.017453292f - (float)PI);
    float f1 = sinf(-yaw * 0.017453292f - (float)PI);
    float f2 = -cosf(-pitch * 0.017453292f);
    float f3 = sinf(-pitch * 0.017453292f);
    double lookX = f1 * f2, lookY = f3, lookZ = f * f2;

    double maxDist = m_reach;

    // Don't reach through a block that vanilla hit in front of the target
    if (!Sponge::Settings::Reach::HitThroughBlocks && current.IsTypeOfBlock())
    {
      Vec3 vec = current.GetHitVec();
      if (vec.GetInstance())
      {
        double dx = vec.GetX() - eyeX;
        double dy = vec.GetY() - eyeY;
        double dz = vec.GetZ() - eyeZ;
        maxDist = fmin(maxDist, sqrt(dx * dx + dy * dy + dz * dz));
      }
    }

    EntityPlayer best;
    double bestDist = maxDist;
    double hitX = 0., hitY = 0., hitZ = 0.;

    for (EntityPlayer &target : world.GetPlayerEntities())
    {
      if (env->IsSameObject(target.GetInstance(), player.GetInstance()) || target.GetHealth() <= 0.f)
        continue;

      // Bounding box, grown by Entity.getCollisionBorderSize() (always 0.1)
      double x = target.GetPosX();
      double y = target.GetPosY();
      double z = target.GetPosZ();
      double halfWidth = target.GetWidth() / 2.0 + 0.1;
      double height = target.GetHeight();

      double dist;
      if (RayIntersectsBox(eyeX, eyeY, eyeZ, lookX, lookY, lookZ,
                           x - halfWidth, y - 0.1, z - halfWidth,
                           x + halfWidth, y + height + 0.1, z + halfWidth,
                           bestDist, dist))
      {
        best = target;
        bestDist = dist;
        hitX = eyeX + lookX * dist;
        hitY = eyeY + lookY * dist;
        hitZ = eyeZ + lookZ * dist;
      }
    }

    if (!best.GetInstance())
      return;

    Vec3 hitVec = Vec3::Create(hitX, hitY, hitZ);
    if (!hitVec.GetInstance())
      return;

    MovingObjectPosition hit = MovingObjectPosition::Create(best, hitVec);
    if (!hit.GetInstance())
      return;

    mc->SetMovingObjectPosition(hit);
  }

  // Slab test. dist is how far along the (normalized) ray the box is entered, 0 if the origin is inside it.
  static bool RayIntersectsBox(double ox, double oy, double oz, double dx, double dy, double dz,
                               double minX, double minY, double minZ, double maxX, double maxY, double maxZ,
                               double maxDist, double &dist)
  {
    double tMin = 0., tMax = maxDist;

    auto axis = [&](double o, double d, double min, double max)
    {
      if (fabs(d) < 1e-9)
        return o >= min && o <= max;

      double t1 = (min - o) / d;
      double t2 = (max - o) / d;
      if (t1 > t2)
        std::swap(t1, t2);

      tMin = fmax(tMin, t1);
      tMax = fmin(tMax, t2);
      return tMin <= tMax;
    };

    if (!axis(ox, dx, minX, maxX) || !axis(oy, dy, minY, maxY) || !axis(oz, dz, minZ, maxZ))
      return false;

    dist = tMin;
    return true;
  }
};
