#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "gui/components.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

class InfoDock : public ModuleBase
{
public:
  void Update() {};

  void RenderOverlay() {};
  void RenderHud()
  {
    if (!Sponge::Settings::InfoDock::ShowFPS && !Sponge::Settings::InfoDock::ShowPing && !Sponge::Settings::InfoDock::ShowTPS && !Sponge::Settings::InfoDock::ShowCoords && !Sponge::Settings::InfoDock::ShowUsername && !Sponge::Settings::InfoDock::ShowIRLTime)
      return;

    bool first = true;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Sponge::Settings::Style::HudRounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::HudBackgroundColor));

    ImGuiViewport *viewport = ImGui::GetMainViewport();
    ImVec2 pos = ImVec2(viewport->Pos.x + viewport->Size.x * 0.5f, viewport->Pos.y + 10.0f);
    ImVec2 pivot = ImVec2(0.5f, 0.0f);

    ImGui::SetNextWindowSize(ImVec2(0, 35));
    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
    ImGui::Begin("info_dock", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoBringToFrontOnFocus);

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() - 2);

    ImGui::PushFont(Sponge::Gui::Fonts::JetBrains14);

    if (Sponge::Settings::InfoDock::ShowFPS)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.0f", Sponge::ClientCache::fps);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("FPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowPing)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.0f", Sponge::ClientCache::ping);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("MS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowTPS)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.0f", Sponge::ClientCache::tps);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("TPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowSpeed)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      // Calculate speed by using lastTickPos and pos
      float distance = Sponge::ClientCache::player.pos.Distance(Sponge::ClientCache::player.lastTickPos);
      float speed = distance / 0.05f; // 0.05 is when tps = 20

      char speedStr[16];
      snprintf(speedStr, sizeof(speedStr), "%.1f", speed);
      float numWidth = ImGui::CalcTextSize("00.0").x; // fixed reserved width
      float actualWidth = ImGui::CalcTextSize(speedStr).x;
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (numWidth - actualWidth)); // right-align

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%s", speedStr);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("BPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowCoords)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.1f", Sponge::ClientCache::player.pos.x);

      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("/").c_str());
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.1f", Sponge::ClientCache::player.pos.y);

      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::AccentColor), Sponge::Gui::Components::StyleFormat("/").c_str());
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%.1f", Sponge::ClientCache::player.pos.z);

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowUsername)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%s", Sponge::ClientCache::GetUsername().c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowIRLTime)
    {
      if (!first)
      {
        Sponge::Gui::Components::VerticalSeperator();
        ImGui::SameLine();
      }

      std::time_t now = std::time(nullptr);
      struct tm timeInfo;
      localtime_s(&timeInfo, &now);
      char buffer[80];
      std::strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeInfo);

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::TextColor), "%s", buffer);

      ImGui::SameLine();
      first = false;
    }

    ImGui::PopFont();

    ImGui::End();

    ImGui::PopStyleColor(1);
    ImGui::PopStyleVar(2);
  }
  void RenderMenu()
  {
    Sponge::Gui::Components::Checkbox("Show FPS", &Sponge::Settings::InfoDock::ShowFPS);
    Sponge::Gui::Components::Checkbox("Show Ping", &Sponge::Settings::InfoDock::ShowPing);
    Sponge::Gui::Components::Checkbox("Show TPS", &Sponge::Settings::InfoDock::ShowTPS);
    Sponge::Gui::Components::Checkbox("Show Speed", &Sponge::Settings::InfoDock::ShowSpeed);
    Sponge::Gui::Components::Checkbox("Show Coords", &Sponge::Settings::InfoDock::ShowCoords);
    Sponge::Gui::Components::Checkbox("Show Username", &Sponge::Settings::InfoDock::ShowUsername);
    Sponge::Gui::Components::Checkbox("Show IRL Time", &Sponge::Settings::InfoDock::ShowIRLTime);
  }

  bool IsEnabled() { return Sponge::Settings::InfoDock::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::InfoDock::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::InfoDock::Enabled = !Sponge::Settings::InfoDock::Enabled;
    return Sponge::Settings::InfoDock::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::InfoDock::Key; }
  int* GetKeyPtr() { return &Sponge::Settings::InfoDock::Key; }

private:
  std::string m_name = "Info Dock";
  std::string m_description = "Shows basic info like coordinates, FPS, and username on screen.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::HUD;
};