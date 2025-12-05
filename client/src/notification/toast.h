#pragma once

#include <string>
#include <chrono>

#include "imgui/imgui.h"

struct Toast
{
  std::string message;
  ImVec4 color;
  float lifetime;
  std::chrono::steady_clock::time_point creationTime;

  Toast(const std::string &msg, const ImVec4 &col, float life = 3.0f) : message(msg), color(col), lifetime(life), creationTime(std::chrono::steady_clock::now()) {}
};