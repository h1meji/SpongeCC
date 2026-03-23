#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/camera.h"
#include "gui/components.h"
#include <gl/GL.h>

class PlayerESP : public ModuleBase
{
public:
  void Update()
  {
  }

  void RenderOverlay()
  {
    if (!Sponge::ClientCache::isInGame)
      return;

    auto drawList = ImGui::GetBackgroundDrawList();

    for (auto plyr : Sponge::ClientCache::players)
    {
      Vector3 renderPos = plyr.GetRenderPos(Sponge::ClientCache::renderPosition, Sponge::ClientCache::renderPartialTicks);

      // Get 8 corners of the bounding box
      Vector3 corners[8] = {
          renderPos - Vector3(-plyr.width / 2, 0.f, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, 0.f, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, 0.f, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, 0.f, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, plyr.height, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, plyr.height, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, plyr.height, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, plyr.height, plyr.width / 2),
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
        if (CameraUtils::WorldToScreen(renderPos - Vector3(0.f, plyr.height, 0.f), headScreenPos))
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
    Sponge::Gui::Components::Checkbox("Show Names", &Sponge::Settings::PlayerESP::ShowName);
    Sponge::Gui::Components::Checkbox("Show Health", &Sponge::Settings::PlayerESP::ShowHealth);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::DropDown("Box Type", Sponge::Settings::PlayerESP::BoxTypeList, &Sponge::Settings::PlayerESP::BoxType, 2);
    
    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::ColorPicker("Line Color", Sponge::Settings::PlayerESP::LineColor);
  }

  bool IsEnabled() { return Sponge::Settings::PlayerESP::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::PlayerESP::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::PlayerESP::Enabled = !Sponge::Settings::PlayerESP::Enabled;
    return Sponge::Settings::PlayerESP::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::PlayerESP::Key; }
  int* GetKeyPtr() { return &Sponge::Settings::PlayerESP::Key; }

private:
  std::string m_name = "Player ESP";
  std::string m_description = "Highlights players through walls for easier visibility.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::VISUAL;
};