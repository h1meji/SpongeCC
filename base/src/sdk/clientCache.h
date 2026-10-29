#pragma once

#include <vector>
#include <atomic>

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

  inline std::atomic<bool> matricesFromRenderThread = false; // set by FrameData while it reads valid matrices every frame

  // ActiveRenderInfo's buffers can briefly hold other matrices, only a perspective projection is the world camera.
  inline bool IsWorldProjection(const Matrix4 &projection)
  {
    return fabsf(projection.m[2][3] + 1.f) < 0.001f && fabsf(projection.m[3][3]) < 0.001f;
  }

  inline bool Validate()
  {
    isValid = SDK::minecraft->GetInstance() != nullptr && SDK::minecraft->GetThePlayer().GetInstance() != nullptr;
    return isValid;
  }

  inline void Update()
  {
    if (!Validate())
      return;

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
    renderPosition = SDK::minecraft->GetRenderManager().GetRenderPos();
    viewerPosition = SDK::minecraft->GetRenderManager().GetViewerPos();

    // Player
    EntityPlayerSP thePlayer = SDK::minecraft->GetThePlayer();
    player = EntityCache(thePlayer);

    // Player List
    std::vector<EntityCache> tempPlayers;
    for (EntityPlayer plyr : SDK::minecraft->GetTheWorld().GetPlayerEntities())
    {
      std::string name = plyr.GetName();

      // Check for local player
      if (name == player.name)
        continue;

      tempPlayers.push_back(EntityCache(plyr));
      playerRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
    }
    players = tempPlayers;
  }
}