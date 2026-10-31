#pragma once

#include <algorithm>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "sdk/frameData.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/camera.h"
#include "gui/components.h"

class Nametags : public ModuleBase
{
private:
  struct Data
  {
    std::string username;
    std::vector<Vector3> bbCorners;
    float distance;
    float health;
    float maxHealth;
    bool isFriend;
    bool isHit;
  };

public:
  void Update() {};

  // Built every frame from FrameData (render thread), so the boxes match the frame on screen.
  std::vector<Data> BuildRenderData()
  {
    std::vector<Data> newData;

    // fall back to the client thread data if the render thread could not read this frame
    std::vector<Sponge::FrameData::Player> players = Sponge::FrameData::players;
    float partialTicks = Sponge::FrameData::partialTicks;
    if (!Sponge::FrameData::valid)
    {
      players.clear();
      partialTicks = Sponge::ClientCache::renderPartialTicks;
      for (const EntityCache &plyr : Sponge::ClientCache::players)
        players.push_back({plyr, plyr.GetRenderPos(Sponge::ClientCache::renderPosition, partialTicks)});
    }

    for (const Sponge::FrameData::Player &framePlayer : players)
    {
      const EntityCache &plyr = framePlayer.entity;
      Vector3 renderPos = framePlayer.renderPos;

      // Get 8 corners of the bounding box
      float halfWidth = plyr.width / 2;
      std::vector<Vector3> corners = {
          renderPos + Vector3(halfWidth, 0.f, halfWidth),
          renderPos + Vector3(-halfWidth, 0.f, halfWidth),
          renderPos + Vector3(-halfWidth, 0.f, -halfWidth),
          renderPos + Vector3(halfWidth, 0.f, -halfWidth),
          renderPos + Vector3(halfWidth, plyr.height, halfWidth),
          renderPos + Vector3(-halfWidth, plyr.height, halfWidth),
          renderPos + Vector3(-halfWidth, plyr.height, -halfWidth),
          renderPos + Vector3(halfWidth, plyr.height, -halfWidth),
      };

      // Calculate distance from lcoal player
      Vector3 userPos = Sponge::ClientCache::player.pos;

      newData.push_back(Data{
          plyr.name,
          corners,
          plyr.pos.Distance(userPos),
          plyr.health,
          plyr.maxHealth,
          false,
          plyr.hurtTime > 0,});
    }

    return newData;
  }

  void RenderOverlay()
  {
    if (!Sponge::ClientCache::isInGame)
      return;

    auto drawList = ImGui::GetBackgroundDrawList();

    for (Data data : BuildRenderData())
    {
      ImU32 color = IM_COL32(Sponge::Settings::Nametags::BackgroundColor[0] * 255, Sponge::Settings::Nametags::BackgroundColor[1] * 255, Sponge::Settings::Nametags::BackgroundColor[2] * 255, Sponge::Settings::Nametags::BackgroundColor[3] * 255);
      ImU32 textColor = IM_COL32(Sponge::Settings::Nametags::TextColor[0] * 255, Sponge::Settings::Nametags::TextColor[1] * 255, Sponge::Settings::Nametags::TextColor[2] * 255, Sponge::Settings::Nametags::TextColor[3] * 255);

      // // Highlight damaged players
      // if (Sponge::Settings::PlayerESP::HighlightHitPlayers && data.isHit)
      // {
      //   color = IM_COL32(Sponge::Settings::PlayerESP::LineColorHit[0] * 255, Sponge::Settings::PlayerESP::LineColorHit[1] * 255, Sponge::Settings::PlayerESP::LineColorHit[2] * 255, Sponge::Settings::PlayerESP::LineColorHit[3] * 255);
      // }

      float left, top, right, bottom;
      if (!GetScreenBounds(data, left, top, right, bottom))
        continue;

      const float padX = 5.f, padY = 3.f, gap = 5.f, barHeight = 2.f, rounding = 4.f, offset = Sponge::Settings::Nametags::Offset;

      float healthFrac = data.maxHealth > 0 ? std::clamp(data.health / data.maxHealth, 0.f, 1.f) : 0.f;
      ImU32 healthColor = IM_COL32((int)(255 * (1.f - healthFrac)), (int)(255 * healthFrac), 60, 255);
      ImU32 subTextColor = IM_COL32(170, 170, 170, (textColor >> IM_COL32_A_SHIFT) & 0xFF);

      char healthText[16], distText[16];
      snprintf(healthText, sizeof(healthText), "%.0f", ceilf(data.health));
      snprintf(distText, sizeof(distText), "%.0fm", data.distance);

      bool showHealth = Sponge::Settings::Nametags::ShowHealth;
      bool showDist = Sponge::Settings::Nametags::ShowDistance;

      ImVec2 nameSize = ImGui::CalcTextSize(data.username.c_str());
      ImVec2 healthSize = showHealth ? ImGui::CalcTextSize(healthText) : ImVec2(0, 0);
      ImVec2 distSize = showDist ? ImGui::CalcTextSize(distText) : ImVec2(0, 0);

      float contentW = nameSize.x;
      if (showHealth)
        contentW += gap + healthSize.x;
      if (showDist)
        contentW += gap + distSize.x;

      float width = contentW + padX * 2;
      float height = nameSize.y + padY * 2 + (showHealth ? barHeight + 2.f : 0.f);

      ImVec2 tagMin(floorf((left + right) / 2 - width / 2), floorf(top - offset - height));
      ImVec2 tagMax(tagMin.x + width, tagMin.y + height);

      drawList->AddRectFilled(tagMin, tagMax, color, rounding);

      float x = tagMin.x + padX;
      float y = tagMin.y + padY;

      drawList->AddText(ImVec2(x, y), textColor, data.username.c_str());
      x += nameSize.x + gap;

      if (showHealth)
      {
        drawList->AddText(ImVec2(x, y), healthColor, healthText);
        x += healthSize.x + gap;
      }

      if (showDist) {
        drawList->AddText(ImVec2(x, y), subTextColor, distText);
      }

      ImU32 lineColor = IM_COL32(Sponge::Settings::Nametags::LineColor[0] * 255, Sponge::Settings::Nametags::LineColor[1] * 255, Sponge::Settings::Nametags::LineColor[2] * 255, Sponge::Settings::Nametags::LineColor[3] * 255);
      if (data.isFriend)
        lineColor = IM_COL32(Sponge::Settings::Nametags::LineColorFriends[0] * 255, Sponge::Settings::Nametags::LineColorFriends[1] * 255, Sponge::Settings::Nametags::LineColorFriends[2] * 255, Sponge::Settings::Nametags::LineColorFriends[3] * 255);
      if (data.isHit && Sponge::Settings::Nametags::HighlightHitPlayers)
        lineColor = IM_COL32(Sponge::Settings::Nametags::LineColorHit[0] * 255, Sponge::Settings::Nametags::LineColorHit[1] * 255, Sponge::Settings::Nametags::LineColorHit[2] * 255, Sponge::Settings::Nametags::LineColorHit[3] * 255);

      ImVec2 barMin(tagMin.x + padX, tagMax.y - padY - barHeight);
      ImVec2 barMax(tagMax.x - padX, tagMax.y - padY);
      drawList->AddRectFilled(barMin, barMax, lineColor, barHeight);
    }
  }

  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::SliderFloat("Offset", &Sponge::Settings::Nametags::Offset, -20.f, 50.f);
    Sponge::Gui::Components::Checkbox("Show Health", &Sponge::Settings::Nametags::ShowHealth);
    Sponge::Gui::Components::Checkbox("Show Distance", &Sponge::Settings::Nametags::ShowDistance);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::ColorPicker("Background Color", Sponge::Settings::Nametags::BackgroundColor);
    Sponge::Gui::Components::ColorPicker("Text Color", Sponge::Settings::Nametags::TextColor);
    Sponge::Gui::Components::ColorPicker("Underline Color", Sponge::Settings::Nametags::TextColor);
    Sponge::Gui::Components::ColorPicker("Friends Color", Sponge::Settings::Nametags::TextColor);

    Sponge::Gui::Components::Checkbox("Highlight Hit Players", &Sponge::Settings::Nametags::HighlightHitPlayers);
    if (Sponge::Settings::PlayerESP::HighlightHitPlayers)
      Sponge::Gui::Components::ColorPicker("Hit Player Color", Sponge::Settings::Nametags::LineColorHit);
  }

  bool IsEnabled() { return Sponge::Settings::Nametags::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::Nametags::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::Nametags::Enabled = !Sponge::Settings::Nametags::Enabled;
    return Sponge::Settings::Nametags::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::Nametags::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::Nametags::Key; }

private:
  std::string m_name = "Nametags";
  std::string m_description = "Display detailed nametags above players heads. Visible to walls.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::VISUAL;

  // Screen space rectangle around the bounding box, false if any corner is off screen.
  static bool GetScreenBounds(const Data &data, float &left, float &top, float &right, float &bottom)
  {
    left = FLT_MAX;
    top = FLT_MAX;
    right = -FLT_MAX;
    bottom = -FLT_MAX;

    for (const Vector3 &position : data.bbCorners)
    {
      Vector2 p;
      if (!CameraUtils::WorldToScreen(position, p))
        return false;

      left = fmin(p.x, left);
      top = fmin(p.y, top);
      right = fmax(p.x, right);
      bottom = fmax(p.y, bottom);
    }

    return right >= 1.f;
  }
};