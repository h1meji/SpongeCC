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

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Settings::Style::hud_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, FloatToImVec4(Settings::Style::hud_background_color));

    ImGui::SetNextWindowSize(ImVec2(0, 35));
    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::Begin("title_bar", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2);

    ImGui::PushFont(Fonts::Inter14);

    ImGui::TextColored(FloatToImVec4(Settings::Style::accent_color), Components::StyleFormat(Sponge::ClientName).c_str());

    ImGui::SameLine();

    ImVec2 windowPos = ImGui::GetWindowPos();
    ImVec2 windowSize = ImGui::GetWindowSize();

    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    ImGui::GetWindowDrawList()->AddLine(
        ImVec2(cursorPos.x, windowPos.y + 7),
        ImVec2(cursorPos.x, windowPos.y + windowSize.y - 8),
        ImGui::GetColorU32(ImGuiCol_Separator),
        2.0f);

    ImGui::Dummy(ImVec2(2, 0)); // advance cursor

    ImGui::SameLine();

    ImGui::TextColored(FloatToImVec4(Settings::Style::text_color), Components::StyleFormat(Sponge::ClientVersion).c_str());

    ImGui::PopFont();

    ImGui::End();

    Notification::Render();

    ImGui::PopStyleColor(1);
    ImGui::PopStyleVar(2);
}