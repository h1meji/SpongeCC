#pragma once

#include <vector>
#include <atomic>
#include <chrono>

#include "sdk/sdk.h"
#include "util/geometry.h"
#include "util/camera.h"
#include "util/math.h"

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
  Vector2 angles;
  int hurtTime = 0;

  // model pose, used by the skeleton esp
  Vector2 prevAngles;
  float bodyYaw = 0.f;
  float prevBodyYaw = 0.f;
  float headYaw = 0.f;
  float prevHeadYaw = 0.f;
  float limbSwing = 0.f;
  float limbSwingAmount = 0.f;
  float prevLimbSwingAmount = 0.f;
  bool isSneaking = false;

  EntityCache(Vector3 pos, Vector3 lastTickPos, float eyeHeight, float height, float width, std::string name, float health, float maxHealth, Vector2 angels, int hurtTime, Vector2 prevAngles, float bodyYaw, float prevBodyYaw, float headYaw, float prevHeadYaw, float limbSwing, float limbSwingAmount, float prevLimbSwingAmount, bool isSneaking)
      : pos(pos), lastTickPos(lastTickPos), eyeHeight(eyeHeight), height(height), width(width), name(name), health(health), maxHealth(maxHealth), angles(angels), hurtTime(hurtTime), prevAngles(prevAngles), bodyYaw(bodyYaw), prevBodyYaw(prevBodyYaw), headYaw(headYaw), prevHeadYaw(prevHeadYaw), limbSwing(limbSwing), limbSwingAmount(limbSwingAmount), prevLimbSwingAmount(prevLimbSwingAmount), isSneaking(isSneaking)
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
    this->angles = plyr.GetAngles();
    this->hurtTime = plyr.GetHurtTime();
    this->prevAngles = Vector2(plyr.GetPrevYaw(), plyr.GetPrevPitch());
    this->bodyYaw = plyr.GetRenderYawOffset();
    this->prevBodyYaw = plyr.GetPrevRenderYawOffset();
    this->headYaw = plyr.GetRotationYawHead();
    this->prevHeadYaw = plyr.GetPrevRotationYawHead();
    this->limbSwing = plyr.GetLimbSwing();
    this->limbSwingAmount = plyr.GetLimbSwingAmount();
    this->prevLimbSwingAmount = plyr.GetPrevLimbSwingAmount();
    this->isSneaking = plyr.IsSneaking();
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
  inline bool isInGame = false;

  inline float fps = 0.f;
  inline float ping = 0.f;
  inline float tps = 0.f;

  inline std::string username = "";

  inline bool isInGui = false;
  inline bool isInInventory = false;
  inline bool isLookingAtBlock = false;

  inline float renderPartialTicks = 1.f;

  inline Matrix4 modelView;
  inline Matrix4 projection;
  inline Vector3 renderPosition;
  inline Vector3 viewerPosition;
  inline int thirdPersonView;

  inline EntityCache player;
  inline std::vector<EntityCache> players;
  inline std::vector<jobject> playerRefs; // global refs matching "players", handed over to FrameData

  inline std::atomic<bool> matricesFromRenderThread = false; // set by FrameData while it reads valid matrices every frame

  inline ItemStack handItem;

  // ActiveRenderInfo's buffers can briefly hold other matrices, only a perspective projection is the world camera.
  inline bool IsWorldProjection(const Matrix4 &projection)
  {
    return fabsf(projection.m[2][3] + 1.f) < 0.001f && fabsf(projection.m[3][3]) < 0.001f;
  }

  inline float mouseSensitivity;
  inline float fov;

  inline bool Validate()
  {
    isValid = SDK::minecraft->GetInstance() != nullptr;
    isInGame = isValid == false ? false : isInGame; // prob wont call "IsInGame()" if game isnt valid, so prevent "isInGame" from being true.
    return isValid;
  }

  inline bool IsInGame()
  {
    isInGame = isValid && SDK::minecraft->GetThePlayer().GetInstance() != nullptr;
    return isInGame;
  }

  inline void Update()
  {
    if (!Validate())
      return;

    // Put here things that can be done in the main menu. example: FPS
    fps = SDK::minecraft->GetFPS();
    username = SDK::minecraft->GetSession().GetUsername();

    if (!IsInGame())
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

    // Player
    EntityPlayerSP thePlayer = SDK::minecraft->GetThePlayer();
    player = EntityCache(thePlayer);

    GameSettings gameSettings = SDK::minecraft->GetGameSettings();
    thirdPersonView = gameSettings.GetThirdPersonView();
    // The modelview matrix from ActiveRenderInfo is relative to the interpolated viewer position (RenderManager.renderPos).
    // Eye height, view bobbing and the third person camera offset are already part of that matrix.
    renderPosition = SDK::minecraft->GetRenderManager().GetRenderPos();

    viewerPosition = SDK::minecraft->GetRenderManager().GetViewerPos();

    // Player List
    WorldClient theWorld = SDK::minecraft->GetTheWorld();
    std::vector<EntityCache> tempPlayers;
    for (EntityPlayer plyr : theWorld.GetPlayerEntities())
    {
      std::string name = plyr.GetName();

      // Check for local player
      if (Sponge::Java::env->IsSameObject(plyr.GetInstance(), thePlayer.GetInstance()))
        continue;

      tempPlayers.push_back(EntityCache(plyr));
      playerRefs.push_back(Java::env->NewGlobalRef(plyr.GetInstance()));
    }
    players = tempPlayers;

    ping = thePlayer.GetNetworkPlayerInfo().GetResponseTime();

    // TPS
    static long lastTick = theWorld.GetTotalWorldTime();
    static auto lastTime = std::chrono::steady_clock::now();

    long newTick = theWorld.GetTotalWorldTime();
    auto newTime = std::chrono::steady_clock::now();

    auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(newTime - lastTime).count();
    if (elapsed >= 1000)
    {
      long tickDelta = newTick - lastTick;
      double seconds = elapsed / 1000.0;
      double newTPS = tickDelta / seconds;

      tps = newTPS > 20.f ? 20.f : newTPS;

      lastTick = newTick;
      lastTime = newTime;
    }

    // GameSettings
    mouseSensitivity = gameSettings.GetSensitivity();
    fov = gameSettings.GetFOV();

    // Inventory
    handItem = Sponge::SDK::minecraft->GetThePlayer().GetInventoryPlayer().GetCurrentItem();
  }
}