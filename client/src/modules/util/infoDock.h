#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "gui/components.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"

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

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, Sponge::Settings::Style::hud_rounding);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::hud_background_color));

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
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.0f", Sponge::ClientCache::fps);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("FPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowPing)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.0f", Sponge::ClientCache::ping);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("MS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowTPS)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.0f", Sponge::ClientCache::tps);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("TPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowSpeed)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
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

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%s", speedStr);
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("BPS").c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowCoords)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.1f", Sponge::ClientCache::player.pos.x);

      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("/").c_str());
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.1f", Sponge::ClientCache::player.pos.y);

      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::accent_color), Sponge::Gui::Components::StyleFormat("/").c_str());
      ImGui::SameLine();
      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), "%.1f", Sponge::ClientCache::player.pos.z);

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowUsername)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), Sponge::ClientCache::username.c_str());

      ImGui::SameLine();
      first = false;
    }

    if (Sponge::Settings::InfoDock::ShowIRLTime)
    {
      if (!first)
      {
        Sponge::Gui::Components::HorizontalSeperator();
        ImGui::SameLine();
      }

      std::time_t now = std::time(nullptr);
      struct tm timeInfo;
      localtime_s(&timeInfo, &now);
      char buffer[80];
      std::strftime(buffer, sizeof(buffer), "%H:%M:%S", &timeInfo);

      ImGui::TextColored(Sponge::Gui::FloatToImVec4(Sponge::Settings::Style::text_color), buffer);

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
    ImGui::Checkbox("Enabled##infodock", &Sponge::Settings::InfoDock::Enabled);
    ImGui::Checkbox("Show FPS##infodock", &Sponge::Settings::InfoDock::ShowFPS);
    ImGui::Checkbox("Show Ping##infodock", &Sponge::Settings::InfoDock::ShowPing);
    ImGui::Checkbox("Show TPS##infodock", &Sponge::Settings::InfoDock::ShowTPS);
    ImGui::Checkbox("Show Speed##infodock", &Sponge::Settings::InfoDock::ShowSpeed);
    ImGui::Checkbox("Show Coords##infodock", &Sponge::Settings::InfoDock::ShowCoords);
    ImGui::Checkbox("Show Username##infodock", &Sponge::Settings::InfoDock::ShowUsername);
    ImGui::Checkbox("Show IRL Time##infodock", &Sponge::Settings::InfoDock::ShowIRLTime);
  }

  bool IsEnabled() { return Sponge::Settings::InfoDock::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::InfoDock::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::InfoDock::Enabled = !Sponge::Settings::InfoDock::Enabled;
    return Sponge::Settings::InfoDock::Enabled;
  }

  std::string GetName() { return m_name; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::InfoDock::Key; }

private:
  std::string m_name = "Info Dock";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;
};