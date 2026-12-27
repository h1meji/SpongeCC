#pragma once

#include <mutex>
#include <vector>
#include <cstring>

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/sdk.h"
#include "sdk/clientCache.h"
#include "util/geometry.h"

// Per-frame render data, read on the game's render thread from the wglSwapBuffers hook.
//
// The client thread samples the game at its own pace, so the partial ticks, camera position, matrices and entity
// positions it reads can each belong to a different frame or tick, which makes anything drawn from them jitter.
// The swap hook runs on the game thread right after the frame was rendered (no tick or new frame can happen in
// between), so everything read there matches what is on screen.
//
// The client thread publishes global refs + field ids (Capture), the render thread only reads primitive fields (Update).
namespace Sponge::FrameData
{
  struct Player
  {
    EntityCache entity; // positions and pose are refreshed every frame
    Vector3 renderPos{0,0,0};  // interpolated position relative to the camera origin, ready for WorldToScreen
  };

  // render thread only
  inline std::vector<Player> players;
  inline float partialTicks = 0.f;
  inline bool valid = false;

  namespace Internal
  {
    struct Fields
    {
      jfieldID posX, posY, posZ;
      jfieldID lastTickPosX, lastTickPosY, lastTickPosZ;
      jfieldID rotationPitch, prevRotationPitch;
      jfieldID renderYawOffset, prevRenderYawOffset;
      jfieldID rotationYawHead, prevRotationYawHead;
      jfieldID limbSwing, limbSwingAmount, prevLimbSwingAmount;
      jfieldID swingProgress, prevSwingProgress;
      jfieldID renderPartialTicks;
      jfieldID renderPosX, renderPosY, renderPosZ;
    };

    inline std::mutex mutex;
    inline Fields fields{};
    inline bool fieldsResolved = false;

    inline jobject timer = nullptr;
    inline jobject renderManager = nullptr;
    inline std::vector<std::pair<jobject, EntityCache>> published; // global refs + client thread data

    // ActiveRenderInfo's matrices are direct buffers, their memory can be read without JNI
    inline const float *modelView = nullptr;
    inline const float *projection = nullptr;

    // Position, partial tick and camera fields are required, a null id would crash the game thread.
    // Pose fields are only used by the skeleton, if one is missing the client thread value is used instead.
    inline bool ResolveFields()
    {
      static bool logged = false;
      bool ok = true;

      auto id = [&](const char *clazz, const char *field, bool required)
      {
        jfieldID fieldId = Java::mapper->GetFieldID(clazz, field).fieldId;
        if (!fieldId && !logged)
          LOG_ERROR("FrameData: %s field %s.%s could not be resolved", required ? "required" : "optional", clazz, field);
        if (!fieldId && required)
          ok = false;
        return fieldId;
      };

      fields = Fields{
          id("Entity", "posX", true), id("Entity", "posY", true), id("Entity", "posZ", true),
          id("Entity", "lastTickPosX", true), id("Entity", "lastTickPosY", true), id("Entity", "lastTickPosZ", true),
          id("Entity", "rotationPitch", false), id("Entity", "prevRotationPitch", false),
          id("EntityLivingBase", "renderYawOffset", false), id("EntityLivingBase", "prevRenderYawOffset", false),
          id("EntityLivingBase", "rotationYawHead", false), id("EntityLivingBase", "prevRotationYawHead", false),
          id("EntityLivingBase", "limbSwing", false), id("EntityLivingBase", "limbSwingAmount", false), id("EntityLivingBase", "prevLimbSwingAmount", false),
          id("EntityLivingBase", "swingProgress", false), id("EntityLivingBase", "prevSwingProgress", false),
          id("Timer", "renderPartialTicks", true),
          id("RenderManager", "renderPosX", true), id("RenderManager", "renderPosY", true), id("RenderManager", "renderPosZ", true),
      };

      logged = true;
      return ok;
    }

    inline const float *GetMatrixAddress(const char *field)
    {
      jobject buffer = Java::mapper->GetField<jobject>(Java::mapper->GetFieldID("ActiveRenderInfo", field), nullptr);
      return buffer ? static_cast<const float *>(Java::env->GetDirectBufferAddress(buffer)) : nullptr;
    }

    enum Failure
    {
      None,
      NoEnv,
      NoFields,
      NoTimer,
      NoRenderManager,
    };

    inline const char *FailureText(int failure)
    {
      switch (failure)
      {
      case NoEnv:
        return "no JNI env on the render thread";
      case NoFields:
        return "required field mappings missing";
      case NoTimer:
        return "timer missing";
      case NoRenderManager:
        return "render manager missing";
      default:
        return "none";
      }
    }

    // Counts frames that could not use the per-frame data, so rare glitches can be traced back from the log.
    // Frames before the first successful read are ignored, the client thread needs one loop to publish its data.
    struct Stats
    {
      ULONGLONG firstCall = 0;
      ULONGLONG windowStart = 0;
      int frames = 0;
      int fallbackFrames = 0;
      int badMatrixFrames = 0;
      int lastFailure = None;
      bool everValid = false;
      bool loggedStartup = false;
    };
    inline Stats stats;

    inline void Track(int failure, bool badMatrices)
    {
      ULONGLONG now = GetTickCount64();
      if (!stats.firstCall)
        stats.firstCall = now;

      if (!stats.everValid)
      {
        if (failure == None)
          stats.everValid = true;
        else
        {
          if (!stats.loggedStartup && now - stats.firstCall > 5000)
          {
            LOG_ERROR("FrameData: per-frame reads have not worked since injecting (%s), using client thread data", FailureText(failure));
            stats.loggedStartup = true;
          }
          return;
        }
      }

      if (!stats.windowStart)
        stats.windowStart = now;

      stats.frames++;
      if (failure != None)
      {
        stats.fallbackFrames++;
        stats.lastFailure = failure;
      }
      if (badMatrices)
        stats.badMatrixFrames++;

      if (now - stats.windowStart < 5000)
        return;

      if (stats.fallbackFrames || stats.badMatrixFrames)
        LOG_ERROR("FrameData: last 5s: %d/%d frames used client thread data (%s), %d/%d frames had no world camera matrices",
                  stats.fallbackFrames, stats.frames, FailureText(stats.lastFailure), stats.badMatrixFrames, stats.frames);

      stats.windowStart = now;
      stats.frames = 0;
      stats.fallbackFrames = 0;
      stats.badMatrixFrames = 0;
      stats.lastFailure = None;
    }

    inline void ReleasePlayers(std::vector<std::pair<jobject, EntityCache>> &list)
    {
      for (auto &[ref, entity] : list)
        Java::env->DeleteGlobalRef(ref);
      list.clear();
    }
  }

  // Client thread: hands the current player list (and their global refs) over to the render thread.
  // The list is only rebuilt once per tick, in between the published list stays (positions are read per frame anyway).
  inline void Capture()
  {
    using namespace Internal;

    // in the PolyPlus lobby "players" holds the lobby avatars, handled the same way as world players
    bool active = ClientCache::isInGame || ClientCache::isInLobby;
    bool republish = !active || ClientCache::playerListChanged;
    ClientCache::playerListChanged = false;

    std::vector<std::pair<jobject, EntityCache>> newPlayers;
    std::vector<jobject> refs;
    refs.swap(ClientCache::playerRefs);

    if (active && refs.size() == ClientCache::players.size())
    {
      for (size_t i = 0; i < refs.size(); i++)
        newPlayers.push_back({refs[i], ClientCache::players[i]});
    }
    else
    {
      for (jobject ref : refs)
        Java::env->DeleteGlobalRef(ref);
    }

    std::lock_guard lock(mutex);

    if (!fieldsResolved)
    {
      if (!ResolveFields())
        return ReleasePlayers(newPlayers);
      fieldsResolved = true;
    }

    // keep the wrappers alive while taking our own global ref, some of them release their ref in the destructor
    if (!timer)
    {
      Timer timerWrapper = SDK::minecraft->GetTimer();
      timer = timerWrapper.GetInstance() ? Java::env->NewGlobalRef(timerWrapper.GetInstance()) : nullptr;
    }

    if (!renderManager)
    {
      RenderManager renderManagerWrapper = SDK::minecraft->GetRenderManager();
      renderManager = renderManagerWrapper.GetInstance() ? Java::env->NewGlobalRef(renderManagerWrapper.GetInstance()) : nullptr;
    }

    if (!modelView || !projection)
    {
      modelView = GetMatrixAddress("MODELVIEW");
      projection = GetMatrixAddress("PROJECTION");
    }

    if (republish)
    {
      ReleasePlayers(published);
      published = std::move(newPlayers);
    }
  }

  // Render thread (wglSwapBuffers hook): reads everything that changes per frame or per tick.
  inline Internal::Failure ReadFrame(bool &badMatrices)
  {
    using namespace Internal;

    valid = false;
    players.clear();
    badMatrices = false;

    std::lock_guard lock(mutex);

    // Only take over the matrices while they actually hold the world camera, otherwise the client thread keeps
    // reading them like before (it also only accepts world camera matrices).
    bool matricesOk = false;
    if (modelView && projection)
    {
      Matrix4 mv, proj;
      std::memcpy(&mv.m[0][0], modelView, sizeof(mv.m));
      std::memcpy(&proj.m[0][0], projection, sizeof(proj.m));

      if (ClientCache::IsWorldProjection(proj))
      {
        ClientCache::modelView = mv;
        ClientCache::projection = proj;
        matricesOk = true;
      }
      else
        badMatrices = true;
    }
    ClientCache::matricesFromRenderThread = matricesOk;

    JavaVM *vm = Java::vm;
    JNIEnv *env = nullptr;
    jint envResult = vm ? vm->GetEnv((void **)&env, JNI_VERSION_1_6) : JNI_ERR;
    if (envResult != JNI_OK || !env)
      return NoEnv;

    if (!fieldsResolved)
      return NoFields;
    if (!timer)
      return NoTimer;
    if (!renderManager)
      return NoRenderManager;

    const Fields &f = fields;

    double pt = env->GetFloatField(timer, f.renderPartialTicks);
    double camX = env->GetDoubleField(renderManager, f.renderPosX);
    double camY = env->GetDoubleField(renderManager, f.renderPosY);
    double camZ = env->GetDoubleField(renderManager, f.renderPosZ);
    partialTicks = (float)pt;

    for (auto &[ref, cached] : published)
    {
      Player p{cached};
      EntityCache &e = p.entity;

      double x = env->GetDoubleField(ref, f.posX);
      double y = env->GetDoubleField(ref, f.posY);
      double z = env->GetDoubleField(ref, f.posZ);
      double lastX = env->GetDoubleField(ref, f.lastTickPosX);
      double lastY = env->GetDoubleField(ref, f.lastTickPosY);
      double lastZ = env->GetDoubleField(ref, f.lastTickPosZ);

      e.pos = Vector3((float)x, (float)y, (float)z);
      e.lastTickPos = Vector3((float)lastX, (float)lastY, (float)lastZ);

      // interpolate in double, floats lose too much precision far away from 0,0
      p.renderPos = Vector3(
          (float)(lastX + (x - lastX) * pt - camX),
          (float)(lastY + (y - lastY) * pt - camY),
          (float)(lastZ + (z - lastZ) * pt - camZ));

      // optional pose fields, keep the client thread value when a mapping is missing
      auto readPose = [&](jfieldID fieldId, float &value)
      {
        if (fieldId)
          value = env->GetFloatField(ref, fieldId);
      };
      readPose(f.rotationPitch, e.angles.y);
      readPose(f.prevRotationPitch, e.prevAngles.y);
      readPose(f.renderYawOffset, e.bodyYaw);
      readPose(f.prevRenderYawOffset, e.prevBodyYaw);
      readPose(f.rotationYawHead, e.headYaw);
      readPose(f.prevRotationYawHead, e.prevHeadYaw);
      readPose(f.limbSwing, e.limbSwing);
      readPose(f.limbSwingAmount, e.limbSwingAmount);
      readPose(f.prevLimbSwingAmount, e.prevLimbSwingAmount);
      readPose(f.swingProgress, e.swingProgress);
      readPose(f.prevSwingProgress, e.prevSwingProgress);

      players.push_back(std::move(p));
    }

    valid = true;
    return None;
  }

  inline void Update()
  {
    bool badMatrices;
    Internal::Failure failure = ReadFrame(badMatrices);
    Internal::Track(failure, badMatrices);
  }

  // Client thread, before the Java interface shuts down.
  inline void Shutdown()
  {
    using namespace Internal;

    std::lock_guard lock(mutex);
    ReleasePlayers(published);

    for (jobject ref : ClientCache::playerRefs)
      Java::env->DeleteGlobalRef(ref);
    ClientCache::playerRefs.clear();

    if (timer)
      Java::env->DeleteGlobalRef(timer);
    if (renderManager)
      Java::env->DeleteGlobalRef(renderManager);

    timer = nullptr;
    renderManager = nullptr;
    modelView = nullptr;
    projection = nullptr;
    fieldsResolved = false;
  }
}
