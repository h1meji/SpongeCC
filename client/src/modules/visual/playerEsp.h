#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "sdk/frameData.h"
#include "util/keys.h"
#include "config/settings.h"
#include "util/camera.h"
#include "gui/components.h"

class PlayerESP : public ModuleBase
{
private:
  struct Data
  {
    float health;
    float maxHealth;
    std::vector<Vector3> bbCorners;
    std::vector<std::pair<Vector3, Vector3>> bones;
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

      std::vector<std::pair<Vector3, Vector3>> bones;
      if (Sponge::Settings::PlayerESP::BoxType == 2)
        bones = BuildSkeleton(plyr, renderPos, partialTicks);

      newData.push_back(Data{
          plyr.health,
          plyr.maxHealth,
          corners,
          bones,
          false,
          plyr.hurtTime > 0,});
    }

    return newData;
  }

  void RenderOverlay()
  {
    if (!Sponge::ClientCache::isInGame && !Sponge::ClientCache::isInLobby)
      return;

    auto drawList = ImGui::GetBackgroundDrawList();

    for (Data data : BuildRenderData())
    {
      ImU32 color = IM_COL32(Sponge::Settings::PlayerESP::LineColor[0] * 255, Sponge::Settings::PlayerESP::LineColor[1] * 255, Sponge::Settings::PlayerESP::LineColor[2] * 255, Sponge::Settings::PlayerESP::LineColor[3] * 255);
      float thickness = Sponge::Settings::PlayerESP::LineThickness;

      // Highlight damaged players
      if (Sponge::Settings::PlayerESP::HighlightHitPlayers && data.isHit)
      {
        color = IM_COL32(Sponge::Settings::PlayerESP::LineColorHit[0] * 255, Sponge::Settings::PlayerESP::LineColorHit[1] * 255, Sponge::Settings::PlayerESP::LineColorHit[2] * 255, Sponge::Settings::PlayerESP::LineColorHit[3] * 255);
      }

      if (Sponge::Settings::PlayerESP::BoxType == 0) // Dynamic 2D Box
      {
        float left, top, right, bottom;
        if (!GetScreenBounds(data, left, top, right, bottom))
          continue;

        drawList->AddRect(ImVec2(left, top), ImVec2(right, bottom), color, 0.f, 0, thickness);
        if (Sponge::Settings::PlayerESP::FilledBox)
        {
          ImU32 colorTop IM_COL32(Sponge::Settings::PlayerESP::FilledBoxTopColor[0] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[1] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[2] * 255, Sponge::Settings::PlayerESP::FilledBoxTopColor[3] * 255);
          ImU32 colorBottom IM_COL32(Sponge::Settings::PlayerESP::FilledBoxBottomColor[0] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[1] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[2] * 255, Sponge::Settings::PlayerESP::FilledBoxBottomColor[3] * 255);
          drawList->AddRectFilledMultiColor(ImVec2(left + thickness, top + thickness), ImVec2(right - thickness, bottom - thickness), colorTop, colorTop, colorBottom, colorBottom);
        }

        if (Sponge::Settings::PlayerESP::ShowHealth)
          DrawHealthBar(drawList, data, top, right, bottom, color);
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
      else if (Sponge::Settings::PlayerESP::BoxType == 2) // Skeleton
      {
        for (const auto &[from, to] : data.bones)
        {
          Vector2 a, b;
          if (!CameraUtils::WorldToScreen(from, a) || !CameraUtils::WorldToScreen(to, b))
            continue;

          drawList->AddLine(a.ToImVec2(), b.ToImVec2(), color, thickness);
        }

        float left, top, right, bottom;
        if (Sponge::Settings::PlayerESP::ShowHealth && GetScreenBounds(data, left, top, right, bottom))
          DrawHealthBar(drawList, data, top, right, bottom, color);
      }
    }
  }

  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::Checkbox("Show Health", &Sponge::Settings::PlayerESP::ShowHealth);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::DropDown("Box Type", Sponge::Settings::PlayerESP::BoxTypeList, &Sponge::Settings::PlayerESP::BoxType, 3);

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

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Highlight Hit Players", &Sponge::Settings::PlayerESP::HighlightHitPlayers);
    if (Sponge::Settings::PlayerESP::HighlightHitPlayers)
      Sponge::Gui::Components::ColorPicker("Hit Player Color", Sponge::Settings::PlayerESP::LineColorHit);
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

  static void DrawHealthBar(ImDrawList *drawList, Data data, float top, float right, float bottom, ImU32 color)
  {
    drawList->AddRectFilled(ImVec2(right + 3, top), ImVec2(right + 1, bottom), color);

    if (data.health <= 0)
      data.health = 0.00001f;

    float scaleFactor = data.health / data.maxHealth;
    float diff = bottom - top;

    drawList->AddRectFilled(ImVec2(right + 3, bottom - (diff * scaleFactor)), ImVec2(right + 1, bottom), ImColor((int)(255 * (1.0 - scaleFactor)), (int)(255 * scaleFactor), 0, 255));
  }

  // Rebuilds the bones of the 1.8.9 player model (ModelBiped.setRotationAngles + RenderPlayer transforms),
  // relative to the render position just like the bounding box corners.
  static std::vector<std::pair<Vector3, Vector3>> BuildSkeleton(const EntityCache &plyr, const Vector3 &feet, float partialTicks)
  {
    auto wrap = [](float angle)
    {
      angle = fmodf(angle, 360.f);
      if (angle >= 180.f)
        angle -= 360.f;
      if (angle < -180.f)
        angle += 360.f;
      return angle;
    };

    // same interpolation RendererLivingEntity uses
    float bodyYaw = plyr.prevBodyYaw + wrap(plyr.bodyYaw - plyr.prevBodyYaw) * partialTicks;
    float headYaw = plyr.prevHeadYaw + wrap(plyr.headYaw - plyr.prevHeadYaw) * partialTicks;
    float pitch = plyr.prevAngles.y + (plyr.angles.y - plyr.prevAngles.y) * partialTicks;
    float swingAmount = fminf(1.f, plyr.prevLimbSwingAmount + (plyr.limbSwingAmount - plyr.prevLimbSwingAmount) * partialTicks);
    float swing = plyr.limbSwing - plyr.limbSwingAmount * (1.f - partialTicks);
    bool sneak = plyr.isSneaking;

    // part rotations (radians), see ModelBiped.setRotationAngles
    float headX = Math::DegToRadiants(pitch);
    float headY = Math::DegToRadiants(wrap(headYaw - bodyYaw));
    float bodyX = sneak ? 0.5f : 0.f;
    float rightArmX = cosf(swing * 0.6662f + (float)PI) * swingAmount + (sneak ? 0.4f : 0.f);
    float leftArmX = cosf(swing * 0.6662f) * swingAmount + (sneak ? 0.4f : 0.f);
    float rightLegX = cosf(swing * 0.6662f) * 1.4f * swingAmount;
    float leftLegX = cosf(swing * 0.6662f + (float)PI) * 1.4f * swingAmount;
    float rightArmY = 0.f, rightArmZ = 0.f, leftArmY = 0.f;

    // arm swing (attacking / using an item), same interpolation as EntityLivingBase.getSwingProgress
    float swingDelta = plyr.swingProgress - plyr.prevSwingProgress;
    if (swingDelta < 0.f)
      swingDelta += 1.f;
    float swingProgress = plyr.prevSwingProgress + swingDelta * partialTicks;

    // the torso twists with the swing, the shoulders move with it
    float bodyY = sinf(sqrtf(swingProgress) * (float)PI * 2.f) * 0.2f;
    Vector3 rightArmPivot(-cosf(bodyY) * 5.f, 2.f, sinf(bodyY) * 5.f);
    Vector3 leftArmPivot(cosf(bodyY) * 5.f, 2.f, -sinf(bodyY) * 5.f);
    if (swingProgress > 0.f)
    {
      float eased = 1.f - swingProgress;
      eased = 1.f - eased * eased * eased * eased;
      float lift = sinf(eased * (float)PI);
      float headFollow = sinf(swingProgress * (float)PI) * -(headX - 0.7f) * 0.75f;

      rightArmX -= lift * 1.2f + headFollow;
      rightArmY += bodyY * 3.f;
      rightArmZ += sinf(swingProgress * (float)PI) * -0.4f;
      leftArmX += bodyY;
      leftArmY += bodyY;
    }

    auto rotX = [](Vector3 v, float a)
    { return Vector3(v.x, v.y * cosf(a) - v.z * sinf(a), v.y * sinf(a) + v.z * cosf(a)); };
    auto rotY = [](Vector3 v, float a)
    { return Vector3(v.x * cosf(a) + v.z * sinf(a), v.y, -v.x * sinf(a) + v.z * cosf(a)); };
    auto rotZ = [](Vector3 v, float a)
    { return Vector3(v.x * cosf(a) - v.y * sinf(a), v.x * sinf(a) + v.y * cosf(a), v.z); };
    auto rotPart = [&](Vector3 v, float x, float y, float z)
    { return rotZ(rotY(rotX(v, x), y), z); };

    // model space (pixels, y down) -> world space relative to the render position
    // modelScale: extra scale PolyPlus applies in preRenderCallback (lobby avatars), around the feet like 0.9375
    float yawRad = Math::DegToRadiants(180.f - bodyYaw);
    float scale = 0.9375f * plyr.modelScale;
    auto toWorld = [&](Vector3 m)
    {
      Vector3 v = (m / 16.f + Vector3(0.f, -1.5078125f + (sneak ? 0.2f : 0.f), 0.f)) * scale;
      v = rotY(Vector3(-v.x, -v.y, v.z), yawRad);
      return feet + v + Vector3(0.f, sneak ? -0.125f : 0.f, 0.f);
    };

    Vector3 headPivot(0.f, sneak ? 1.f : 0.f, 0.f);
    Vector3 headTop = headPivot + rotY(rotX(Vector3(0.f, -8.f, 0.f), headX), headY);

    Vector3 rightShoulder = rightArmPivot + rotPart(Vector3(-1.f, 0.f, 0.f), rightArmX, rightArmY, rightArmZ);
    Vector3 leftShoulder = leftArmPivot + rotPart(Vector3(1.f, 0.f, 0.f), leftArmX, leftArmY, 0.f);
    Vector3 rightHand = rightArmPivot + rotPart(Vector3(-1.f, 10.f, 0.f), rightArmX, rightArmY, rightArmZ);
    Vector3 leftHand = leftArmPivot + rotPart(Vector3(1.f, 10.f, 0.f), leftArmX, leftArmY, 0.f);

    float legY = sneak ? 9.f : 12.f;
    float legZ = sneak ? 4.f : 0.f;
    Vector3 rightHip(-1.9f, legY, legZ);
    Vector3 leftHip(1.9f, legY, legZ);
    Vector3 rightFoot = rightHip + rotX(Vector3(0.f, 12.f, 0.f), rightLegX);
    Vector3 leftFoot = leftHip + rotX(Vector3(0.f, 12.f, 0.f), leftLegX);

    Vector3 chest(0.f, 2.f, 0.f);
    Vector3 pelvis = sneak ? Vector3(0.f, legY, legZ) : rotX(Vector3(0.f, 12.f, 0.f), bodyX);

    std::vector<std::pair<Vector3, Vector3>> bones = {
        {headPivot, headTop},
        {headPivot, chest},
        {chest, pelvis},
        {rightShoulder, leftShoulder},
        {rightShoulder, rightHand},
        {leftShoulder, leftHand},
        {rightHip, leftHip},
        {rightHip, rightFoot},
        {leftHip, leftFoot},
    };

    for (auto &[from, to] : bones)
    {
      from = toWorld(from);
      to = toWorld(to);
    }

    return bones;
  }
};