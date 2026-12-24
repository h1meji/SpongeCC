#include "gui.h"
#include "pch.h"

#include "sponge.h"
#include "notification/notification.h"
#include "modules/modules.h"
#include "util/performance.h"
#include "config/settings.h"
#include "gui/components.h"

//
// Function for rendering static item such as notification or text with information.
//
void Sponge::Gui::RenderHud()
{
  Performance::HudCall();

  Sponge::Modules::RenderHud();

  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Settings::Style::HudRounding);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
  ImGui::PushStyleColor(ImGuiCol_WindowBg, FloatToImVec4(Settings::Style::HudBackgroundColor));

  Notification::Render();

  ImGui::PopStyleColor(1);
  ImGui::PopStyleVar(2);
}