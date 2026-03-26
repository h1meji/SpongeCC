#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/camera.h"
#include "gui/components.h"

class PlayerESP : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame)
      return;

    std::vector<Data> newData;

    for (auto plyr : Sponge::ClientCache::players)
    {
      Vector3 renderPos = plyr.GetRenderPos(Sponge::ClientCache::renderPosition, Sponge::ClientCache::renderPartialTicks);

      // Get 8 corners of the bounding box
      std::vector<Vector3> corners = {
          renderPos - Vector3(-plyr.width / 2, 0.f, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, 0.f, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, 0.f, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, 0.f, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, plyr.height, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, plyr.height, -plyr.width / 2),
          renderPos - Vector3(plyr.width / 2, plyr.height, plyr.width / 2),
          renderPos - Vector3(-plyr.width / 2, plyr.height, plyr.width / 2),
      };

      newData.push_back(Data{
          plyr.health,
          plyr.maxHealth,
          corners,
          false});
    }

    m_renderData = newData;
  }

  void RenderOverlay()
  {
    if (!Sponge::ClientCache::isInGame)
      return;

    auto drawList = ImGui::GetBackgroundDrawList();

    for (Data data : m_renderData)
    {
      if (Sponge::Settings::PlayerESP::BoxType == 0) // Dynamic 2D Box
      {
        float left = FLT_MAX;
        float top = FLT_MAX;
        float right = FLT_MIN;
        float bottom = FLT_MIN;

        bool allVisible = true;
        for (Vector3 position : data.bbCorners)
        {
          Vector2 p;
          if (!CameraUtils::WorldToScreen(position, p))
          {
            allVisible = false;
            break;
          }

          left = fmin(p.x, left);
          top = fmin(p.y, top);
          right = fmax(p.x, right);
          bottom = fmax(p.y, bottom);
        }

        if (!allVisible || right < 1.0000f)
          continue;

        ImU32 color = IM_COL32(Sponge::Settings::PlayerESP::LineColor[0] * 255, Sponge::Settings::PlayerESP::LineColor[1] * 255, Sponge::Settings::PlayerESP::LineColor[2] * 255, Sponge::Settings::PlayerESP::LineColor[3] * 255);
        float thickness = Sponge::Settings::PlayerESP::LineThickness;

        drawList->AddRect(ImVec2(left, top), ImVec2(right, bottom), color, 0.f, 0, thickness);
        if (Sponge::Settings::PlayerESP::FilledBox)
        {
          ImU32 colorTop IM_COL32(Sponge::Settings::PlayerESP::FilledBoxTopColor[0] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[1] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[2] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[3] * 255);
          ImU32 colorBottom IM_COL32(Sponge::Settings::PlayerESP::FilledBoxBottomColor[0] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[1] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[2] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[3] * 255);
          drawList->AddRectFilledMultiColor(ImVec2(left + thickness, top + thickness), ImVec2(right - thickness, bottom - thickness), colorTop, colorTop, colorBottom, colorBottom);
        }

        if (Sponge::Settings::PlayerESP::ShowHealth)
        {
          drawList->AddRectFilled(ImVec2(right + 3, top), ImVec2(right + 1, bottom), color);

          if (data.health <= 0)
            data.health = 0.00001f;

          float scaleFactor = data.health / data.maxHealth;
          float diff = bottom - top;

          drawList->AddRectFilled(ImVec2(right + 3, bottom - (diff * scaleFactor)), ImVec2(right + 1, bottom), ImColor((int)(255 * (1.0 - scaleFactor)), (int)(255 * scaleFactor), 0, 255));
        }
      }
      else if (Sponge::Settings::PlayerESP::BoxType == 1) // 3D Box
      {
        Vector2 screenCorners[8];
        bool allVisible = true;

        if (data.bbCorners.size() < 8)
          continue;

        for (int i = 0; i < 8; i++)
        {
          if (!CameraUtils::WorldToScreen(data.bbCorners[i], screenCorners[i]))
          {
            allVisible = false;
            break;
          }
        }

        if (!allVisible)
          continue;

        ImU32 color = IM_COL32(Sponge::Settings::PlayerESP::LineColor[0] * 255, Sponge::Settings::PlayerESP::LineColor[1] * 255, Sponge::Settings::PlayerESP::LineColor[2] * 255, Sponge::Settings::PlayerESP::LineColor[3] * 255);
        float thickness = Sponge::Settings::PlayerESP::LineThickness;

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

        if (Sponge::Settings::PlayerESP::ShowHealth)
        {
          Vector2 top = Vector2(0, 0);
          Vector2 bottom = Vector2(0, 0);

          for (int i = 0; i < 4; i++)
          {
            if (screenCorners[i].x > bottom.x)
              bottom = screenCorners[i];

            if (screenCorners[i + 4].x > top.x)
              top = screenCorners[i + 4];
          }

          if (top == Vector2(0, 0) || bottom == Vector2(0, 0))
            continue;

          drawList->AddLine(ImVec2(top.x + 2, top.y), ImVec2(bottom.x + 2, bottom.y), color, 2.f);

          if (data.health <= 0)
            data.health = 0.00001f;

          float t = data.health / data.maxHealth;
          Vector2 healthPoint = bottom + (top - bottom) * t;

          drawList->AddLine(ImVec2(healthPoint.x + 2, healthPoint.y), ImVec2(bottom.x + 2, bottom.y), ImColor((int)(255 * (1.0 - t)), (int)(255 * t), 0, 255), 2.f);
        }
      }
    }
  }

  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::Checkbox("Show Health", &Sponge::Settings::PlayerESP::ShowHealth);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::DropDown("Box Type", Sponge::Settings::PlayerESP::BoxTypeList, &Sponge::Settings::PlayerESP::BoxType, 2);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::ColorPicker("Line Color", Sponge::Settings::PlayerESP::LineColor);
    Sponge::Gui::Components::SliderFloat("Line Thickness", &Sponge::Settings::PlayerESP::LineThickness, .1f, 10.f);

    if (Sponge::Settings::PlayerESP::BoxType == 0)
    {
      Sponge::Gui::Components::Checkbox("Filled Box", &Sponge::Settings::PlayerESP::FilledBox);
      if (Sponge::Settings::PlayerESP::FilledBox)
      {
        Sponge::Gui::Components::ColorPicker("Filled Box Top Color", Sponge::Settings::PlayerESP::FilledBoxTopColor);
        Sponge::Gui::Components::ColorPicker("Filled Box Bottom Color", Sponge::Settings::PlayerESP::FilledBoxBottomColor);
      }
    }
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
  int *GetKeyPtr() { return &Sponge::Settings::PlayerESP::Key; }

private:
  std::string m_name = "Player ESP";
  std::string m_description = "Highlights players through walls for easier visibility.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::VISUAL;

  struct Data
  {
    float health;
    float maxHealth;
    std::vector<Vector3> bbCorners;
    bool isFriend;
  };

  std::vector<Data> m_renderData;
};