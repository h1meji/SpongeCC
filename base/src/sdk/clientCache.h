#pragma once

#include "sdk/sdk.h"
#include "util/geometry.h"

struct EntityCache
{
  Vector3 pos;
  Vector3 lastTickPos;
  float eyeHeight;

  float height;

  EntityCache(Vector3 pos, Vector3 lastTickPos, float eyeHeight, float height)
      : pos(pos), lastTickPos(lastTickPos), eyeHeight(eyeHeight), height(height) {}
  EntityCache() {}
};

namespace Sponge::ClientCache
{
  inline bool isInGui = false;
  inline bool isInInventory = false;
  inline bool isLookingAtBlock = false;

  inline Matrix4 modelView;
  inline Matrix4 projection;
  inline Vector3 renderPosition;
  inline Vector3 viewerPosition;

  inline EntityCache player;

  inline bool Validate()
  {
    return SDK::minecraft->GetInstance() != nullptr && SDK::minecraft->GetThePlayer() != nullptr;
  }

  inline void Update()
  {
    if (!Validate())
      return;

    isInGui = SDK::minecraft->IsInGui();
    isInInventory = SDK::minecraft->IsInInventory();

    MovingObjectPosition *movingObjectPos = SDK::minecraft->GetMovingObjectPosition();
    isLookingAtBlock = movingObjectPos ? movingObjectPos->IsTypeOfBlock() : false;

    modelView = SDK::activeRenderInfo->GetModelView();
    projection = SDK::activeRenderInfo->GetProjection();

    renderPosition = SDK::minecraft->GetRenderManager()->GetRenderPos();
    viewerPosition = SDK::minecraft->GetRenderManager()->GetViewerPos();

    // Player
    EntityPlayerSP *thePlayer = SDK::minecraft->GetThePlayer();
    Vector3 pos = thePlayer->GetPosition();
    Vector3 lastTickPos = thePlayer->GetLastTickPosition();
    float eyeHeight = thePlayer->GetEyeHeight();
    float height = thePlayer->GetHeight();
    player = EntityCache(pos, lastTickPos, eyeHeight, height);

    // Fix values
    renderPosition += Vector3(0.f, player.eyeHeight, 0.f) * 2.f; // I don't know why this has to go times 2, but it works!
  }
}