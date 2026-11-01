#pragma once

#include <atomic>
#include <chrono>
#include <cmath>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"
#include "java/hook/javaHook.h"
#include "notification/notification.h"
#include "modules/settings/weapons.h"

// JNI IDs and global refs used by the Reach hook
struct ReachIds
{
  jclass vec3Class = nullptr; // global refs
  jclass mopClass = nullptr;
  jclass minecraftClass = nullptr;
  jobject typeBlock = nullptr;

  jfieldID theMinecraft, objectMouseOver, thePlayer, theWorld, playerEntities;
  jfieldID posX, posY, posZ, lastTickPosX, lastTickPosY, lastTickPosZ;
  jfieldID yaw, pitch, prevYaw, prevPitch, width, height;
  jfieldID typeOfHit, hitVec, entityHit;
  jfieldID vecX, vecY, vecZ;
  jmethodID getEyeHeight, getHealth, vec3Init, mopInit, toArray;
};

// Hooks EntityRenderer.getMouseOver(F)V: vanilla runs first, then if it didn't find an entity
// we raytrace the players ourselves up to the reach distance and put the hit in Minecraft.objectMouseOver.
// clickMouse() attacks whatever objectMouseOver points at without checking the distance again.
//
// The hook runs on the game thread, so it only uses ctx.env with IDs / global refs prepared on the module thread.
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

  inline static ReachIds s_ids;

  bool PrepareIds()
  {
    JNIEnv *env = Sponge::Java::env;
    JNIMapper *m = Sponge::Java::mapper.get();
    ReachIds &i = s_ids;

    auto global = [env](jobject o) { return o ? env->NewGlobalRef(o) : nullptr; };

    i.vec3Class = (jclass)global(m->GetClass("Vec3"));
    i.mopClass = (jclass)global(m->GetClass("MovingObjectPosition"));
    i.minecraftClass = (jclass)global(m->GetClass("Minecraft"));
    i.typeBlock = global(m->GetField<jobject>(m->GetFieldID("MovingObjectPosition$MovingObjectType", "BLOCK")));

    i.theMinecraft = m->GetFieldID("Minecraft", "theMinecraft").fieldId;
    i.objectMouseOver = m->GetFieldID("Minecraft", "objectMouseOver").fieldId;
    i.thePlayer = m->GetFieldID("Minecraft", "thePlayer").fieldId;
    i.theWorld = m->GetFieldID("Minecraft", "theWorld").fieldId;
    i.playerEntities = m->GetFieldID("World", "playerEntities").fieldId;

    i.posX = m->GetFieldID("Entity", "posX").fieldId;
    i.posY = m->GetFieldID("Entity", "posY").fieldId;
    i.posZ = m->GetFieldID("Entity", "posZ").fieldId;
    i.lastTickPosX = m->GetFieldID("Entity", "lastTickPosX").fieldId;
    i.lastTickPosY = m->GetFieldID("Entity", "lastTickPosY").fieldId;
    i.lastTickPosZ = m->GetFieldID("Entity", "lastTickPosZ").fieldId;
    i.yaw = m->GetFieldID("Entity", "rotationYaw").fieldId;
    i.pitch = m->GetFieldID("Entity", "rotationPitch").fieldId;
    i.prevYaw = m->GetFieldID("Entity", "prevRotationYaw").fieldId;
    i.prevPitch = m->GetFieldID("Entity", "prevRotationPitch").fieldId;
    i.width = m->GetFieldID("Entity", "width").fieldId;
    i.height = m->GetFieldID("Entity", "height").fieldId;

    i.typeOfHit = m->GetFieldID("MovingObjectPosition", "typeOfHit").fieldId;
    i.hitVec = m->GetFieldID("MovingObjectPosition", "hitVec").fieldId;
    i.entityHit = m->GetFieldID("MovingObjectPosition", "entityHit").fieldId;

    i.vecX = m->GetFieldID("Vec3", "xCoord").fieldId;
    i.vecY = m->GetFieldID("Vec3", "yCoord").fieldId;
    i.vecZ = m->GetFieldID("Vec3", "zCoord").fieldId;

    i.getEyeHeight = m->GetMethodID("Entity", "getEyeHeight").methodId;
    i.getHealth = m->GetMethodID("EntityLivingBase", "getHealth").methodId;
    i.vec3Init = m->GetMethodID("Vec3", "init").methodId;
    i.mopInit = m->GetMethodID("MovingObjectPosition", "initEntity").methodId;

    jclass listClass = env->FindClass("java/util/List");
    i.toArray = listClass ? env->GetMethodID(listClass, "toArray", "()[Ljava/lang/Object;") : nullptr;
    if (env->ExceptionCheck())
      env->ExceptionClear();

    return i.vec3Class && i.mopClass && i.minecraftClass && i.typeBlock &&
           i.theMinecraft && i.objectMouseOver && i.thePlayer && i.theWorld && i.playerEntities &&
           i.posX && i.posY && i.posZ && i.lastTickPosX && i.lastTickPosY && i.lastTickPosZ &&
           i.yaw && i.pitch && i.prevYaw && i.prevPitch && i.width && i.height &&
           i.typeOfHit && i.hitVec && i.entityHit && i.vecX && i.vecY && i.vecZ &&
           i.getEyeHeight && i.getHealth && i.vec3Init && i.mopInit && i.toArray;
  }

  void Install()
  {
    if (!PrepareIds())
    {
      m_installFailed = true;
      LOG_ERROR("Reach: failed to resolve the needed classes/fields/methods");
      Sponge::Notification::AddNotification("REACH: MISSING MAPPINGS, MODULE WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
      return;
    }

    JNIMapper *m = Sponge::Java::mapper.get();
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

          if (ctx.env->PushLocalFrame(64) != 0)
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
    const ReachIds &i = s_ids;

    jobject mc = env->GetStaticObjectField(i.minecraftClass, i.theMinecraft);
    if (!mc)
      return;

    jobject player = env->GetObjectField(mc, i.thePlayer);
    jobject world = env->GetObjectField(mc, i.theWorld);
    if (!player || !world)
      return;

    // Vanilla already found an entity
    jobject current = env->GetObjectField(mc, i.objectMouseOver);
    if (current && env->GetObjectField(current, i.entityHit))
      return;

    // Eye position and look vector, the same way Entity.getPositionEyes / getLook do it
    auto lerp = [partialTicks](double a, double b) { return a + (b - a) * partialTicks; };

    double eyeX = lerp(env->GetDoubleField(player, i.lastTickPosX), env->GetDoubleField(player, i.posX));
    double eyeY = lerp(env->GetDoubleField(player, i.lastTickPosY), env->GetDoubleField(player, i.posY)) + env->CallFloatMethod(player, i.getEyeHeight);
    double eyeZ = lerp(env->GetDoubleField(player, i.lastTickPosZ), env->GetDoubleField(player, i.posZ));

    float yaw = (float)lerp(env->GetFloatField(player, i.prevYaw), env->GetFloatField(player, i.yaw));
    float pitch = (float)lerp(env->GetFloatField(player, i.prevPitch), env->GetFloatField(player, i.pitch));

    float f = cosf(-yaw * 0.017453292f - (float)PI);
    float f1 = sinf(-yaw * 0.017453292f - (float)PI);
    float f2 = -cosf(-pitch * 0.017453292f);
    float f3 = sinf(-pitch * 0.017453292f);
    double lookX = f1 * f2, lookY = f3, lookZ = f * f2;

    double maxDist = m_reach;

    // Don't reach through a block that vanilla hit in front of the target
    if (current && !Sponge::Settings::Reach::HitThroughBlocks)
    {
      jobject type = env->GetObjectField(current, i.typeOfHit);
      jobject vec = env->GetObjectField(current, i.hitVec);
      if (type && vec && env->IsSameObject(type, i.typeBlock))
      {
        double dx = env->GetDoubleField(vec, i.vecX) - eyeX;
        double dy = env->GetDoubleField(vec, i.vecY) - eyeY;
        double dz = env->GetDoubleField(vec, i.vecZ) - eyeZ;
        maxDist = fmin(maxDist, sqrt(dx * dx + dy * dy + dz * dz));
      }
    }

    jobject list = env->GetObjectField(world, i.playerEntities);
    if (!list)
      return;
    jobjectArray players = (jobjectArray)env->CallObjectMethod(list, i.toArray);
    if (!players || env->ExceptionCheck())
      return;

    jobject best = nullptr;
    double bestDist = maxDist;
    double hitX = 0., hitY = 0., hitZ = 0.;

    jsize count = env->GetArrayLength(players);
    for (jsize n = 0; n < count; n++)
    {
      jobject target = env->GetObjectArrayElement(players, n);
      if (!target)
        continue;

      if (env->IsSameObject(target, player) || env->CallFloatMethod(target, i.getHealth) <= 0.f)
      {
        env->DeleteLocalRef(target);
        continue;
      }

      // Bounding box, grown by Entity.getCollisionBorderSize() (always 0.1)
      double x = env->GetDoubleField(target, i.posX);
      double y = env->GetDoubleField(target, i.posY);
      double z = env->GetDoubleField(target, i.posZ);
      double halfWidth = env->GetFloatField(target, i.width) / 2.0 + 0.1;
      double height = env->GetFloatField(target, i.height);

      double dist;
      if (RayIntersectsBox(eyeX, eyeY, eyeZ, lookX, lookY, lookZ,
                           x - halfWidth, y - 0.1, z - halfWidth,
                           x + halfWidth, y + height + 0.1, z + halfWidth,
                           bestDist, dist))
      {
        if (best)
          env->DeleteLocalRef(best);
        best = target;
        bestDist = dist;
        hitX = eyeX + lookX * dist;
        hitY = eyeY + lookY * dist;
        hitZ = eyeZ + lookZ * dist;
        continue;
      }

      env->DeleteLocalRef(target);
    }

    if (!best)
      return;

    jobject vec = env->NewObject(i.vec3Class, i.vec3Init, hitX, hitY, hitZ);
    if (!vec)
      return;
    jobject mop = env->NewObject(i.mopClass, i.mopInit, best, vec);
    if (!mop)
      return;

    env->SetObjectField(mc, i.objectMouseOver, mop);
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
