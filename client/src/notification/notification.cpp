#include "notification.h"
#include "pch.h"

void Sponge::Notification::AddNotification(const std::string &message, const ImVec4 &color, float lifetime)
{
  std::lock_guard lock(toasts_mutex);
  toasts.emplace_back(message, color, lifetime);
}

void Sponge::Notification::Render()
{
  std::lock_guard lock(toasts_mutex);

  const float FADE_DURATION = 1.f;
  const float PADDING = 10.0f;
  const float SPACING = 6.0f;
  const ImVec2 SCREEN_SIZE = ImGui::GetIO().DisplaySize;

  float y = SCREEN_SIZE.y - PADDING;

  for (int i = static_cast<int>(toasts.size()) - 1; i >= 0; i--)
  {
    Toast &toast = toasts[i];
    float elapsed = std::chrono::duration<float>(std::chrono::steady_clock::now() - toast.creationTime).count();

    if (elapsed > toast.lifetime)
    {
      toasts.erase(toasts.begin() + i);
      continue;
    }

    float alpha = std::clamp((toast.lifetime - elapsed) / FADE_DURATION, 0.f, 1.f);
    ImVec4 color = toast.color;
    color.w = alpha;

    ImGui::PushStyleColor(ImGuiCol_Text, color);
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 1.0f, 1.0f, alpha));

    ImGui::SetNextWindowBgAlpha(alpha);
    ImGui::SetNextWindowPos(ImVec2(SCREEN_SIZE.x - PADDING, y), ImGuiCond_Always, ImVec2(1.0f, 1.0f));

    ImGui::Begin(("##toast" + std::to_string(i)).c_str(), nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove);
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow()); // TO DO: this is a simple solution, but still flikers. maybe "mod" imgui library to include some custom window flag.

    ImGui::Text("%s", toast.message.c_str());
    ImVec2 windowSize = ImGui::GetWindowSize();
    ImGui::End();

    ImGui::PopStyleColor(2);

    y -= windowSize.y + SPACING;
  }
}
