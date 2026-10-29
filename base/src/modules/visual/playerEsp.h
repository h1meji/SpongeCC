#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "sdk/frameData.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/camera.h"
#include <gl/GL.h>

class PlayerESP : public ModuleBase
{
public:
  void Update()
  {
  }

  void RenderOverlay()
  {
    if (!Sponge::ClientCache::isValid)
      return;

    auto drawList = ImGui::GetBackgroundDrawList();

    // per-frame data from the render thread, client thread data if that could not be read this frame
    std::vector<Sponge::FrameData::Player> players = Sponge::FrameData::players;
    if (!Sponge::FrameData::valid)
    {
      players.clear();
      for (const EntityCache &plyr : Sponge::ClientCache::players)
        players.push_back({plyr, plyr.GetRenderPos(Sponge::ClientCache::renderPosition, Sponge::ClientCache::renderPartialTicks)});
    }

    for (const Sponge::FrameData::Player &framePlayer : players)
    {
      const EntityCache &plyr = framePlayer.entity;
      Vector3 renderPos = framePlayer.renderPos;

      // Get 8 corners of the bounding box
      float halfWidth = plyr.width / 2;
      Vector3 corners[8] = {
          renderPos + Vector3(halfWidth, 0.f, halfWidth),
          renderPos + Vector3(-halfWidth, 0.f, halfWidth),
          renderPos + Vector3(-halfWidth, 0.f, -halfWidth),
          renderPos + Vector3(halfWidth, 0.f, -halfWidth),
          renderPos + Vector3(halfWidth, plyr.height, halfWidth),
          renderPos + Vector3(-halfWidth, plyr.height, halfWidth),
          renderPos + Vector3(-halfWidth, plyr.height, -halfWidth),
          renderPos + Vector3(halfWidth, plyr.height, -halfWidth),
      };

      // Project all 8 corners to screen space
      Vector2 screenCorners[8];
      bool allVisible = true;
      for (int i = 0; i < 8; i++)
      {
        if (!CameraUtils::WorldToScreen(corners[i], screenCorners[i]))
        {
          allVisible = false;
          break;
        }
      }

      if (!allVisible)
        continue;

      // Draw box edges
      ImU32 color = IM_COL32(255, 255, 255, 255);
      float thickness = 1.0f;

      // Bottom face
      drawList->AddLine(screenCorners[0].ToImVec2(), screenCorners[1].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[1].ToImVec2(), screenCorners[2].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[2].ToImVec2(), screenCorners[3].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[3].ToImVec2(), screenCorners[0].ToImVec2(), color, thickness);

      // Top face
      drawList->AddLine(screenCorners[4].ToImVec2(), screenCorners[5].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[5].ToImVec2(), screenCorners[6].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[6].ToImVec2(), screenCorners[7].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[7].ToImVec2(), screenCorners[4].ToImVec2(), color, thickness);

      // Vertical edges
      drawList->AddLine(screenCorners[0].ToImVec2(), screenCorners[4].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[1].ToImVec2(), screenCorners[5].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[2].ToImVec2(), screenCorners[6].ToImVec2(), color, thickness);
      drawList->AddLine(screenCorners[3].ToImVec2(), screenCorners[7].ToImVec2(), color, thickness);

      // Draw name and health
      if (Sponge::Settings::PlayerESP::ShowName || Sponge::Settings::PlayerESP::ShowHealth)
      {
        Vector2 headScreenPos;
        if (CameraUtils::WorldToScreen(renderPos + Vector3(0.f, plyr.height, 0.f), headScreenPos))
        {
          std::string text = "";
          if (Sponge::Settings::PlayerESP::ShowName && !Sponge::Settings::PlayerESP::ShowHealth)
          {
            text += plyr.name;
          }
          else if (!Sponge::Settings::PlayerESP::ShowName && Sponge::Settings::PlayerESP::ShowHealth)
          {
            text += std::format("{:.2f}/{:.2f}", plyr.health, plyr.maxHealth);
          }
          else if (Sponge::Settings::PlayerESP::ShowName && Sponge::Settings::PlayerESP::ShowHealth)
          {
            text += std::format("{} | {:.2f}/{:.2f}", plyr.name, plyr.health, plyr.maxHealth);
          }

          ImVec2 textSize = ImGui::CalcTextSize(text.c_str());
          ImVec2 textPos = ImVec2(headScreenPos.x - textSize.x / 2, headScreenPos.y - textSize.y);
          drawList->AddText(textPos, IM_COL32(255, 255, 255, 255), text.c_str());
        }
      }
    }
  }

  void RenderHud() {};
  void RenderMenu()
  {
    ImGui::Checkbox("Enabled##pesp", &Sponge::Settings::PlayerESP::Enabled);
    ImGui::Checkbox("Show Names##pesp", &Sponge::Settings::PlayerESP::ShowName);
    ImGui::Checkbox("Show Health##pesp", &Sponge::Settings::PlayerESP::ShowHealth);
  }

  bool IsEnabled() { return Sponge::Settings::PlayerESP::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::PlayerESP::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::PlayerESP::Enabled = !Sponge::Settings::PlayerESP::Enabled;
    return Sponge::Settings::PlayerESP::Enabled;
  }

  std::string GetName() { return m_name; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::PlayerESP::Key; }

private:
  std::string m_name = "ESP";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::VISUAL;
};