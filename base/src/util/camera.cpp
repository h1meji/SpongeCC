#include "camera.h"

#include <imgui/imgui.h>

#include "sdk/clientCache.h"
#include "util/math.h"

Vector3 CameraUtils::GetCameraPosition(const Matrix4 &modelView)
{
  Matrix4 inversed = modelView.Inverse();
  return Vector3(inversed.m[3][0], inversed.m[3][1], inversed.m[3][2]);
}

bool CameraUtils::WorldToScreen(const Vector3 &position, Vector2 &screenPosition, const Matrix4 &modelView, const Matrix4 &projection, float screenWidth, float screenHeight)
{
  Vector4 clip = Math::Multiply(
      Math::Multiply(
          Vector4(position.x, position.y, position.z, 1.0f),
          modelView),
      projection);

  Vector3 ndc(
      clip.x / clip.w,
      clip.y / clip.w,
      clip.z / clip.w);

  if (ndc.z < 1 || ndc.z > 1.15)
    return false;

  float invW = 1.0f / ndc.z;
  ndc.x *= invW;
  ndc.y *= invW;
  ndc.z *= invW;

  screenPosition.x = (ndc.x * 0.5f + 0.5f) * screenWidth;
  screenPosition.y = (1.0f - (ndc.y * 0.5f + 0.5f)) * screenHeight;

  return true;
}

bool CameraUtils::WorldToScreenS(const Vector3 &position, Vector2 &screenPosition)
{
  ImVec2 screenSize = ImGui::GetIO().DisplaySize;
  return WorldToScreen(Sponge::ClientCache::renderPosition - position, screenPosition, Sponge::ClientCache::modelView, Sponge::ClientCache::projection, screenSize.x, screenSize.y);
}

bool CameraUtils::WorldToScreen(const Vector3 &position, Vector2 &screenPosition)
{
  ImVec2 screenSize = ImGui::GetIO().DisplaySize;
  return WorldToScreen(position, screenPosition, Sponge::ClientCache::modelView, Sponge::ClientCache::projection, screenSize.x, screenSize.y);
}