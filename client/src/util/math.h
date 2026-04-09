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

  inline float RadiantsToDeg(double x)
  {
    return (float)x * 180.f / (float)PI;
  }

  inline Vector2 GetAngles(Vector3 pos, Vector3 target)
  {
    double d_x = target.x - pos.x;
    double d_y = target.y - pos.y;
    double d_z = target.z - pos.z;

    double hypothenuse = sqrt(d_x * d_x + d_z * d_z);
    float yaw = RadiantsToDeg(atan2(d_z, d_x)) - 90.f;
    float pitch = RadiantsToDeg(-atan2(d_y, hypothenuse));

    return Vector2(yaw, pitch);
  }

  inline float WrapAngleTo180(float angle)
  {
    angle = std::fmod(angle, 360.0f);
    if (angle >= 180.0f)
    {
      angle -= 360.0f;
    }

    if (angle < -180.0f)
    {
      angle += 360.0f;
    }

    return angle;
  }

  inline Vector2 WrapAngleTo180(Vector2 angle)
  {
    return Vector2{
        WrapAngleTo180(angle.x),
        WrapAngleTo180(angle.y),
    };
  }
};