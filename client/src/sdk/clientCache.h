#pragma once

#include <vector>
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

  EntityCache(Vector3 pos, Vector3 lastTickPos, float eyeHeight, float height, float width, std::string name, float health, float maxHealth, Vector2 angels)
      : pos(pos), lastTickPos(lastTickPos), eyeHeight(eyeHeight), height(height), width(width), name(name), health(health), maxHealth(maxHealth), angles(angels)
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
  }

  EntityCache() {}

  Vector3 GetRenderPos(Vector3 renderPos, float renderPartialTicks)
  {
    return renderPos - this->lastTickPos + (this->lastTickPos - this->pos) * renderPartialTicks;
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

    modelView = SDK::activeRenderInfo->GetModelView();
    projection = SDK::activeRenderInfo->GetProjection();

    // Player
    EntityPlayerSP thePlayer = SDK::minecraft->GetThePlayer();
    player = EntityCache(thePlayer);

    GameSettings gameSettings = SDK::minecraft->GetGameSettings();
    thirdPersonView = gameSettings.GetThirdPersonView();
    Vector3 temp_renderPosition = SDK::minecraft->GetRenderManager().GetRenderPos() + (Vector3(0.f, player.eyeHeight, 0.f) * 2.f); // I don't know why this has to go times 2, but it works!
    if (thirdPersonView != 0)
    {
      Vector3 cameraPos = CameraUtils::GetCameraPosition(modelView);
      Vector2 angles = player.angles;
      float eyeHeight = player.eyeHeight;

      Vector3 relativeEyePosToPlayer = {0, eyeHeight, 0};
      cameraPos = cameraPos - relativeEyePosToPlayer;

      float distance = sqrt(cameraPos.x * cameraPos.x + cameraPos.y * cameraPos.y + cameraPos.z * cameraPos.z) * 2;

      if (thirdPersonView == 2)
      {
        distance = -distance;
      }

      // This whole calculation came from gaspers source from their reach module, which you can find in this cheat as well
      float cos = std::cos(Math::DegToRadiants(angles.x + 90.0f));
      float sin = std::sin(Math::DegToRadiants(angles.x + 90.0f));
      float cosPitch = std::cos(Math::DegToRadiants(angles.y));
      float sinPitch = std::sin(Math::DegToRadiants(angles.y));

      float x = temp_renderPosition.x - (cos * distance * cosPitch);
      float y = temp_renderPosition.y + (distance * sinPitch);
      float z = temp_renderPosition.z - (sin * distance * cosPitch);

      temp_renderPosition = Vector3(x, y, z);
    }
    renderPosition = temp_renderPosition;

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
  }
}