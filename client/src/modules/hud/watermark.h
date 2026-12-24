#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "gui/components.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

class Watermark : public ModuleBase
{
public:
  void Update() {};

  void RenderOverlay() {};
  void RenderHud()
  {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Sponge::Settings::Style::HudRounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::HudBackgroundColor));

    ImGui::SetNextWindowSize(ImVec2(0, 35));
    ImGui::SetNextWindowPos(ImVec2(10, 10));
    ImGui::Begin("title_bar", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2);

    ImGui::PushFont(Sponge::Gui::Fonts::JetBrains14);

    ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat(Sponge::ClientName).c_str());

    if (Sponge::Settings::Watermark::ShowVersion)
    {
      ImGui::SameLine();

      Sponge::Gui::Components::VerticalSeperator();

      ImGui::SameLine();

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), Sponge::Gui::Components::StyleFormat(Sponge::ClientVersion).c_str());
    }
    ImGui::PopFont();

    ImGui::End();

    ImGui::PopStyleColor(1);
    ImGui::PopStyleVar(2);
  }
  void RenderMenu()
  {
    Sponge::Gui::Components::Checkbox("Show Client Version", &Sponge::Settings::Watermark::ShowVersion);
  }

  bool IsEnabled() { return Sponge::Settings::Watermark::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::Watermark::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::Watermark::Enabled = !Sponge::Settings::Watermark::Enabled;
    return Sponge::Settings::Watermark::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::Watermark::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::Watermark::Key; }

private:
  std::string m_name = "Watermark";
  std::string m_description = "Shows the clients watermark on screen.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::HUD;
};