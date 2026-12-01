#pragma once

#include <vector>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "gui/components.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/performance.h"
#include "gui/components.h"

class DebugHUD : public ModuleBase
{
public:
  void Update()
  {
  }

  void RenderOverlay() {};
  void RenderHud()
  {
    // update vars
    uint64_t now = GetTickCount64();
    if (now - lastSampleTime >= 250)
    {
      lastSampleTime = now;

      Performance::cpu = (float)Performance::GetCpuPercent();
      // Performance::gpu = (float)GetGpuPercent();
      Performance::ram = Performance::GetRamGB();
    }

    if (now - lastVectorUpdate >= 1000)
    {
      lastVectorUpdate = now;

      cpuV.push_back(Performance::cpu);
      // gpuV.push_back(gpu);
      ramV.push_back(Performance::ram);

      overlayFpsV.push_back(Performance::overlayFps);
      hudFpsV.push_back(Performance::hudFps);
      upsV.push_back(Performance::ups);

      igFpsV.push_back(Sponge::ClientCache::fps);
      pingV.push_back(Sponge::ClientCache::ping);
      tpsV.push_back(Sponge::ClientCache::tps);
    }

    // DRAWING
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(10.f, 10.f));
    
    ImGui::SetNextWindowSize(ImVec2(0.f, 0.f));
    ImGui::Begin("debug_hud", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize);
    
    ImGui::PushFont(Sponge::Gui::Fonts::JetBrains12);
    ImGui::Text(Sponge::Gui::Components::StyleFormat("Debug Stats").c_str());

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 7);

    ImVec2 min = ImGui::GetWindowPos();
    ImVec2 max = ImVec2(
        min.x + ImGui::GetWindowWidth(),
        ImGui::GetCursorScreenPos().y);

    ImDrawList *dl = ImGui::GetWindowDrawList();
    dl->AddLine(
        ImVec2(min.x, max.y),
        ImVec2(max.x, max.y),
        ImGui::GetColorU32(ImGuiCol_Separator),
        2.0f);

    ImGui::Dummy(ImVec2(0, 2)); // advance cursor

    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 5);

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("Overlay FPS").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Performance::overlayFps);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##overlayFpsGraph", overlayFpsV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("HUD FPS").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Performance::hudFps);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##hudFpsGraph", hudFpsV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("UPS").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Performance::ups);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##upsGraph", upsV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::NewLine();

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("CPU%").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Performance::cpu);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##cpuGraph", cpuV, Sponge::Settings::DebugHUD::MaxGraphSize);

    // ImGui::Text("GPU%        %f.1", Performance::gpu);
    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("RAM%").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Performance::ram);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##ramGraph", ramV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::NewLine();

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("InGame FPS").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Sponge::ClientCache::fps);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##igFpsGraph", igFpsV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("Ping").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Sponge::ClientCache::ping);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##pingGraph", pingV, Sponge::Settings::DebugHUD::MaxGraphSize);

    ImGui::TextUnformatted(Sponge::Gui::Components::StyleFormat("TPS").c_str());
    ImGui::SameLine(96);
    ImGui::Text("%3.1f", Sponge::ClientCache::tps);
    ImGui::SameLine(139);
    Sponge::Gui::Components::DrawMiniGraph("##tpsGraph", tpsV, Sponge::Settings::DebugHUD::MaxGraphSize);
    ImGui::PopFont();

    ImGui::End();

    ImGui::PopStyleVar();
  }
  void RenderMenu()
  {
    Sponge::Gui::Components::SliderInt("Max Graph Size", &Sponge::Settings::DebugHUD::MaxGraphSize, 1, 1000);
  }

  bool IsEnabled() { return Sponge::Settings::DebugHUD::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::DebugHUD::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::DebugHUD::Enabled = !Sponge::Settings::DebugHUD::Enabled;
    return Sponge::Settings::DebugHUD::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::DebugHUD::Key; }
  int* GetKeyPtr() { return &Sponge::Settings::DebugHUD::Key; }

private:
  std::string m_name = "Debug HUD";
  std::string m_description = "Displays technical debug information about the game state.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::HUD;

  // vars
  std::vector<float> hudFpsV;
  std::vector<float> overlayFpsV;
  std::vector<float> upsV;

  std::vector<float> cpuV;
  // std::vector<float> gpuV;
  std::vector<float> ramV;

  std::vector<float> igFpsV;
  std::vector<float> pingV;
  std::vector<float> tpsV;

  uint64_t lastSampleTime = 0;
  uint64_t lastVectorUpdate = 0;
};