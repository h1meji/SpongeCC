#pragma once

#include <vector>
#include <atomic>
#include <chrono>

#include "sdk/sdk.h"
#include "util/geometry.h"

struct EntityCache
{
  Vector3 pos;
  Vector3 lastTickPos;
  float eyeHeight;
  float width;
  float height;
  std::string name;
  float health;
  float maxHealth;

  EntityCache(Vector3 pos, Vector3 lastTickPos, float eyeHeight, float height, float width, std::string name, float health, float maxHealth)
      : pos(pos), lastTickPos(lastTickPos), eyeHeight(eyeHeight), height(height), width(width), name(name), health(health), maxHealth(maxHealth)
  {
  }

  EntityCache(EntityPlayer plyr)
  {
    this->pos = plyr.GetPosition();
    this->lastTickPos = plyr.GetLastTickPosition();
    this->eyeHeight = plyr.GetEyeHeight();
    this->height = plyr.GetHeight();
    this->width = plyr.GetWidth();
    this->name = plyr.GetName();
    this->health = plyr.GetHealth();
    this->maxHealth = plyr.GetMaxHealth();
  }

  EntityCache() {}

  // Interpolated position relative to the render position, ready for WorldToScreen.
  Vector3 GetRenderPos(Vector3 renderPos, float renderPartialTicks) const
  {
    return this->lastTickPos + (this->pos - this->lastTickPos) * renderPartialTicks - renderPos;
  }
};

namespace Sponge::ClientCache
{
  inline bool isValid = false;

  inline bool isInGui = false;
  inline bool isInInventory = false;
  inline bool isLookingAtBlock = false;

  inline float renderPartialTicks = 1.f;

  inline Matrix4 modelView;
  inline Matrix4 projection;
  inline Vector3 renderPosition;
  inline Vector3 viewerPosition;

  inline EntityCache player;
  inline std::vector<EntityCache> players;
  inline std::vector<jobject> playerRefs; // global refs matching "players", handed over to FrameData
  inline bool playerListChanged = false;  // "players" was rebuilt (once per tick), FrameData takes the new refs

  inline std::atomic<bool> matricesFromRenderThread = false; // set by FrameData while it reads valid matrices every frame

  // ActiveRenderInfo's buffers can briefly hold other matrices, only a perspective projection is the world camera.
  inline bool IsWorldProjection(const Matrix4 &projection)
  {
    return fabsf(projection.m[2][3] + 1.f) < 0.001f && fabsf(projection.m[3][3]) < 0.001f;
  }

  inline bool Validate()
  {
    isValid = SDK::minecraft->GetInstance() != nullptr && SDK::minecraft->GetThePlayer().GetInstance() != nullptr && !SDK::minecraft->IsInPolyPlusLobbyScreen();
    return isValid;
  }

  namespace Internal
  {
    // The player list only changes once per game tick (50ms), only positions are read every update.
    constexpr std::chrono::milliseconds TickInterval{50};
    inline std::chrono::steady_clock::time_point lastTickUpdate;

    // Our own global refs to the players in "players" (same order), so their positions can be read every update
    // without rebuilding the list. FrameData gets separate refs through playerRefs.
    inline std::vector<jobject> trackedRefs;

    struct MotionFields
    {
      jfieldID posX, posY, posZ;
      jfieldID lastTickPosX, lastTickPosY, lastTickPosZ;
    };
    inline MotionFields motionFields{};
    inline bool motionResolved = false;
    inline bool motionOk = false;

    // Without these fields positions are only read once per tick.
    inline bool ResolveMotionFields()
    {
      if (motionResolved)
        return motionOk;
      motionResolved = true;

      auto id = [](const char *clazz, const char *field)
      { return Java::mapper->GetFieldID(clazz, field).fieldId; };

      motionFields = MotionFields{
          id("Entity", "posX"), id("Entity", "posY"), id("Entity", "posZ"),
          id("Entity", "lastTickPosX"), id("Entity", "lastTickPosY"), id("Entity", "lastTickPosZ"),
      };

      const MotionFields &f = motionFields;
      motionOk = f.posX && f.posY && f.posZ && f.lastTickPosX && f.lastTickPosY && f.lastTickPosZ;
      if (!motionOk)
        LOG_ERROR("ClientCache: position fields could not be resolved, players only update once per tick");

      return motionOk;
    }

    // Raw field reads with cached ids, the part of EntityCache(EntityPlayer) that changes every tick.
    inline void ReadMotion(jobject entity, EntityCache &e)
    {
      JNIEnv *env = Java::env;
      const MotionFields &f = motionFields;

      e.pos = Vector3((float)env->GetDoubleField(entity, f.posX), (float)env->GetDoubleField(entity, f.posY), (float)env->GetDoubleField(entity, f.posZ));
      e.lastTickPos = Vector3((float)env->GetDoubleField(entity, f.lastTickPosX), (float)env->GetDoubleField(entity, f.lastTickPosY), (float)env->GetDoubleField(entity, f.lastTickPosZ));
    }

    inline void ReleaseTracked()
    {
      for (jobject ref : trackedRefs)
        Java::env->DeleteGlobalRef(ref);
      trackedRefs.clear();
    }

    inline void ClearPlayers()
    {
      ReleaseTracked();
      players.clear();
      lastTickUpdate = {}; // the first valid update rebuilds everything
    }
  }

  // Once per tick: the player list and everything that doesn't change between ticks.
  inline void UpdateTick(EntityPlayerSP &thePlayer)
  {
    player = EntityCache(thePlayer);

    // Player List
    Internal::ReleaseTracked();
    std::vector<EntityCache> tempPlayers;
    for (EntityPlayer plyr : SDK::minecraft->GetTheWorld().GetPlayerEntities())
    {
      // Check for local player
      if (Java::env->IsSameObject(plyr.GetInstance(), thePlayer.GetInstance()))
        continue;

      tempPlayers.push_back(EntityCache(plyr));
      Internal::trackedRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
      playerRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
    }
    players = std::move(tempPlayers);
    playerListChanged = true;
  }

  // Between ticks: only positions, read straight from the fields.
  inline void UpdateMotion(EntityPlayerSP &thePlayer)
  {
    if (!Internal::ResolveMotionFields())
      return;

    Internal::ReadMotion(thePlayer.GetInstance(), player);

    for (size_t i = 0; i < players.size() && i < Internal::trackedRefs.size(); i++)
      Internal::ReadMotion(Internal::trackedRefs[i], players[i]);
  }

  inline void Update()
  {
    if (!Validate())
    {
      Internal::ClearPlayers();
      return;
    }

    auto now = std::chrono::steady_clock::now();
    bool tick = now - Internal::lastTickUpdate >= Internal::TickInterval;
    if (tick)
      Internal::lastTickUpdate = now;

    EntityPlayerSP thePlayer = SDK::minecraft->GetThePlayer();

    isInGui = SDK::minecraft->IsInGui();
    isInInventory = SDK::minecraft->IsInInventory();

    MovingObjectPosition movingObjectPos = SDK::minecraft->GetMovingObjectPosition();
    isLookingAtBlock = movingObjectPos.IsTypeOfBlock();

    renderPartialTicks = SDK::minecraft->GetTimer().GetRenderPartialTicks();

    if (!matricesFromRenderThread)
    {
      Matrix4 newModelView = SDK::activeRenderInfo->GetModelView();
      Matrix4 newProjection = SDK::activeRenderInfo->GetProjection();
      if (IsWorldProjection(newProjection))
      {
        modelView = newModelView;
        projection = newProjection;
      }
    }

    // The modelview matrix from ActiveRenderInfo is relative to the interpolated viewer position (RenderManager.renderPos).
    // Eye height, view bobbing and the third person camera offset are already part of that matrix.
    RenderManager renderManager = SDK::minecraft->GetRenderManager();
    renderPosition = renderManager.GetRenderPos();
    viewerPosition = renderManager.GetViewerPos();

    if (tick)
      UpdateTick(thePlayer);
    else
      UpdateMotion(thePlayer);
  }

  // Client thread, before the Java interface shuts down.
  inline void Shutdown()
  {
    Internal::ClearPlayers();
  }
}
