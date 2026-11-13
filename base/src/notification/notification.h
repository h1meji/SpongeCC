#pragma once

#include <string>
#include <vector>
#include <mutex>

#include "imgui/imgui.h"

#include "toast.h"

namespace Sponge
{
  namespace Notification
  {
    void AddNotification(const std::string& message, const ImVec4& color, float lifetime = 6.0f);
    void Render();

    inline std::vector<Toast> toasts;
    inline std::mutex toasts_mutex;
  }
}