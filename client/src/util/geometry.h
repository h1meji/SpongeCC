#pragma once
#include <algorithm>
#include <cmath>

#include <imgui/imgui.h>

struct Vector2
{
  float x{NAN};
  float y{NAN};

  Vector2() {};
  Vector2(const float x, const float y) : x(x), y(y) {}

  Vector2 operator+(const Vector2 &rhs) const { return Vector2(x + rhs.x, y + rhs.y); }
  Vector2 operator+(const float rhs) const { return Vector2(x + rhs, y + rhs); }
  Vector2 operator-(const Vector2 &rhs) const { return Vector2(x - rhs.x, y - rhs.y); }
  Vector2 operator-(const float rhs) const { return Vector2(x - rhs, y - rhs); }
  Vector2 operator*(const Vector2 &rhs) const { return Vector2(x * rhs.x, y * rhs.y); }
  Vector2 operator*(const float rhs) const { return Vector2(x * rhs, y * rhs); }
  Vector2 operator/(const Vector2 &rhs) const { return Vector2(x / rhs.x, y / rhs.y); }
  Vector2 operator/(const float rhs) const { return Vector2(x / rhs, y / rhs); }

  bool operator==(const Vector2 &rhs) const { return x == rhs.x && y == rhs.y; }

  Vector2 &operator+=(const Vector2 &rhs) { return *this = *this + rhs; }
  Vector2 &operator+=(const float &rhs) { return *this = *this + rhs; }
  Vector2 &operator-=(const Vector2 &rhs) { return *this = *this - rhs; }
  Vector2 &operator-=(const float &rhs) { return *this = *this - rhs; }
  Vector2 &operator*=(const Vector2 &rhs) { return *this = *this * rhs; }
  Vector2 &operator*=(const float &rhs) { return *this = *this * rhs; }
  Vector2 &operator/=(const Vector2 &rhs) { return *this = *this / rhs; }
  Vector2 &operator/=(const float &rhs) { return *this = *this / rhs; }

  float Length() const { return std::sqrt(x * x + y * y); }
  Vector2 Normalize() const { return *this * (1.0f / Length()); }
  Vector2 Invert() const { return Vector2{-x, -y}; }
  float Distance(const Vector2 &rhs) const { return (*this - rhs).Length(); }

  ImVec2 ToImVec2() const { return ImVec2(x, y); }
};

struct Vector3
{
  float x{NAN};
  float y{NAN};
  float z{NAN};

  Vector3() {};
  Vector3(const float x, const float y, const float z) : x(x), y(y), z(z) {}

  Vector3 operator+(const Vector3 &rhs) const { return Vector3(x + rhs.x, y + rhs.y, z + rhs.z); }
  Vector3 operator+(const float rhs) const { return Vector3(x + rhs, y + rhs, z + rhs); }
  Vector3 operator-(const Vector3 &rhs) const { return Vector3(x - rhs.x, y - rhs.y, z - rhs.z); }
  Vector3 operator-(const float rhs) const { return Vector3(x - rhs, y - rhs, z - rhs); }
  Vector3 operator*(const Vector3 &rhs) const { return Vector3(x * rhs.x, y * rhs.y, z * rhs.z); }
  Vector3 operator*(const float rhs) const { return Vector3(x * rhs, y * rhs, z * rhs); }
  Vector3 operator/(const Vector3 &rhs) const { return Vector3(x / rhs.x, y / rhs.y, z / rhs.z); }
  Vector3 operator/(const float rhs) const { return Vector3(x / rhs, y / rhs, z / rhs); }

  bool operator==(const Vector3 &rhs) const { return x == rhs.x && y == rhs.y && z == rhs.z; }

  Vector3 &operator+=(const Vector3 &rhs) { return *this = *this + rhs; }
  Vector3 &operator+=(const float &rhs) { return *this = *this + rhs; }
  Vector3 &operator-=(const Vector3 &rhs) { return *this = *this - rhs; }
  Vector3 &operator-=(const float &rhs) { return *this = *this - rhs; }
  Vector3 &operator*=(const Vector3 &rhs) { return *this = *this * rhs; }
  Vector3 &operator*=(const float &rhs) { return *this = *this * rhs; }
  Vector3 &operator/=(const Vector3 &rhs) { return *this = *this / rhs; }
  Vector3 &operator/=(const float &rhs) { return *this = *this / rhs; }

  float Length() const { return std::sqrt(x * x + y * y + z * z); }
  Vector3 Normalize() const { return *this * (1.0f / Length()); }
  Vector3 Invert() const { return Vector3{-x, -y, -z}; }
  float Distance(const Vector3 &rhs) const { return (*this - rhs).Length(); }
};

struct Vector4
{
  float x{NAN};
  float y{NAN};
  float z{NAN};
  float w{NAN};

  Vector4() {};
  Vector4(const float x, const float y, const float z, const float w) : x(x), y(y), z(z), w(w) {}

  Vector4 operator+(const Vector4 &rhs) const { return Vector4(x + rhs.x, y + rhs.y, z + rhs.z, w + rhs.w); }
  Vector4 operator+(const float rhs) const { return Vector4(x + rhs, y + rhs, z + rhs, w + rhs); }
  Vector4 operator-(const Vector4 &rhs) const { return Vector4(x - rhs.x, y - rhs.y, z - rhs.z, w - rhs.w); }
  Vector4 operator-(const float rhs) const { return Vector4(x - rhs, y - rhs, z - rhs, w - rhs); }
  Vector4 operator*(const Vector4 &rhs) const { return Vector4(x * rhs.x, y * rhs.y, z * rhs.z, w * rhs.w); }
  Vector4 operator*(const float rhs) const { return Vector4(x * rhs, y * rhs, z * rhs, w * rhs); }
  Vector4 operator/(const Vector4 &rhs) const { return Vector4(x / rhs.x, y / rhs.y, z / rhs.z, w / rhs.w); }
  Vector4 operator/(const float rhs) const { return Vector4(x / rhs, y / rhs, z / rhs, w / rhs); }

  bool operator==(const Vector4 &rhs) const { return x == rhs.x && y == rhs.y && z == rhs.z && w == rhs.w; }

  Vector4 &operator+=(const Vector4 &rhs) { return *this = *this + rhs; }
  Vector4 &operator+=(const float &rhs) { return *this = *this + rhs; }
  Vector4 &operator-=(const Vector4 &rhs) { return *this = *this - rhs; }
  Vector4 &operator-=(const float &rhs) { return *this = *this - rhs; }
  Vector4 &operator*=(const Vector4 &rhs) { return *this = *this * rhs; }
  Vector4 &operator*=(const float &rhs) { return *this = *this * rhs; }
  Vector4 &operator/=(const Vector4 &rhs) { return *this = *this / rhs; }
  Vector4 &operator/=(const float &rhs) { return *this = *this / rhs; }

  float Length() const { return std::sqrt(x * x + y * y + z * z + w * w); }
  Vector4 Normalize() const { return *this * (1.0f / Length()); }
  Vector4 Invert() const { return Vector4{-x, -y, -z, -w}; }
  float Distance(const Vector4 &rhs) const { return (*this - rhs).Length(); }
};

struct Matrix4
{
  float m[4][4]{};

  Matrix4() = default;
  explicit Matrix4(float diag)
  {
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        m[i][j] = (i == j) ? diag : 0.0f;
  }

  static Matrix4 Identity() { return Matrix4(1.0f); }

  Matrix4 operator+(const Matrix4 &rhs) const
  {
    Matrix4 result;
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        result.m[i][j] = m[i][j] + rhs.m[i][j];
    return result;
  }

  Matrix4 operator-(const Matrix4 &rhs) const
  {
    Matrix4 result;
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        result.m[i][j] = m[i][j] - rhs.m[i][j];
    return result;
  }

  Matrix4 operator*(const Matrix4 &rhs) const
  {
    Matrix4 result;
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        for (int k = 0; k < 4; k++)
          result.m[i][j] += m[i][k] * rhs.m[k][j];
    return result;
  }

  Vector4 operator*(const Vector4 &v) const
  {
    return {
        m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z + m[0][3] * v.w,
        m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z + m[1][3] * v.w,
        m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z + m[2][3] * v.w,
        m[3][0] * v.x + m[3][1] * v.y + m[3][2] * v.z + m[3][3] * v.w};
  }

  Matrix4 Transpose() const
  {
    Matrix4 t;
    for (int i = 0; i < 4; i++)
      for (int j = 0; j < 4; j++)
        t.m[j][i] = m[i][j];
    return t;
  }

  float Determinant() const
  {
    auto det3 = [](float a1, float a2, float a3,
                   float b1, float b2, float b3,
                   float c1, float c2, float c3) -> float
    {
      return a1 * (b2 * c3 - b3 * c2) - a2 * (b1 * c3 - b3 * c1) + a3 * (b1 * c2 - b2 * c1);
    };

    float det = 0.0f;
    det += m[0][0] * det3(m[1][1], m[1][2], m[1][3], m[2][1], m[2][2], m[2][3], m[3][1], m[3][2], m[3][3]);
    det -= m[0][1] * det3(m[1][0], m[1][2], m[1][3], m[2][0], m[2][2], m[2][3], m[3][0], m[3][2], m[3][3]);
    det += m[0][2] * det3(m[1][0], m[1][1], m[1][3], m[2][0], m[2][1], m[2][3], m[3][0], m[3][1], m[3][3]);
    det -= m[0][3] * det3(m[1][0], m[1][1], m[1][2], m[2][0], m[2][1], m[2][2], m[3][0], m[3][1], m[3][2]);
    return det;
  }

  Matrix4 Inverse() const
  {
    Matrix4 inv;
    float det = Determinant();
    if (std::fabs(det) < 1e-6f)
      return Matrix4();

    float invDet = 1.0f / det;
    for (int i = 0; i < 4; i++)
    {
      for (int j = 0; j < 4; j++)
      {
        float sub[3][3];
        int subi = 0;
        for (int r = 0; r < 4; r++)
        {
          if (r == i)
            continue;
          int subj = 0;
          for (int c = 0; c < 4; c++)
          {
            if (c == j)
              continue;
            sub[subi][subj++] = m[r][c];
          }
          subi++;
        }

        float subdet =
            sub[0][0] * (sub[1][1] * sub[2][2] - sub[1][2] * sub[2][1]) -
            sub[0][1] * (sub[1][0] * sub[2][2] - sub[1][2] * sub[2][0]) +
            sub[0][2] * (sub[1][0] * sub[2][1] - sub[1][1] * sub[2][0]);

        inv.m[j][i] = ((i + j) % 2 ? -1 : 1) * subdet * invDet;
      }
    }

    return inv;
  }
};