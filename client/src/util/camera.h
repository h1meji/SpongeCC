#pragma once

#include "geometry.h"

namespace CameraUtils
{
  Vector3 GetCameraPosition(const Matrix4 &modelView);
  bool WorldToScreen(const Vector3 &position, Vector2 &screenPosition, const Matrix4 &modelView, const Matrix4 &projection, float screenWidth, float screenHeight);
  bool WorldToScreenS(const Vector3 &position, Vector2 &screenPosition);
  bool WorldToScreen(const Vector3 &position, Vector2 &screenPosition);
};