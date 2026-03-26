#pragma once

#include "geometry.h"

constexpr double PI = 3.141592653589793238462643383279502884197;

namespace Math
{
  inline Vector4 Multiply(const Vector4 &v, const Matrix4 &m)
  {
    return Vector4(
        v.x * m.m[0][0] + v.y * m.m[1][0] + v.z * m.m[2][0] + v.w * m.m[3][0],
        v.x * m.m[0][1] + v.y * m.m[1][1] + v.z * m.m[2][1] + v.w * m.m[3][1],
        v.x * m.m[0][2] + v.y * m.m[1][2] + v.z * m.m[2][2] + v.w * m.m[3][2],
        v.x * m.m[0][3] + v.y * m.m[1][3] + v.z * m.m[2][3] + v.w * m.m[3][3]);
  }

  inline float DegToRadiants(float x)
  {
    return x * (float)PI / 180.f;
  }
};