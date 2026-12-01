#pragma once

#include <atomic>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"
#include "util/keys.h"
#include "modules/settings/weapons.h"

class AimAssist : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame ||
        Sponge::ClientCache::isInGui ||
        Sponge::Gui::menuOpen)
      return;

    // Checks
    if (Sponge::Settings::AimAssist::BlockCheck && Sponge::ClientCache::isLookingAtBlock)
    {
      m_target = Vector3();
      return;
    }

    if (Sponge::Settings::AimAssist::RequireMousePress && !Sponge::Keys::IsDown(VK_LBUTTON))
    {
      m_target = Vector3();
      return;
    }

    if (Sponge::Settings::AimAssist::RequireMouseMovement && !Sponge::Keys::IsMouseMoving())
    {
      m_target = Vector3();
      return;
    }

    if (Sponge::Settings::AimAssist::WeaponOnly && !Weapons::IsWeapon(Sponge::ClientCache::handItem.GetItem()))
    {
      m_target = Vector3();
      return;
    }

    // Checks need to add:
    // - Require Sprint

    Vector3 pos = Sponge::ClientCache::player.pos;
    Vector3 eyePos = pos + Vector3(0.f, Sponge::ClientCache::player.eyeHeight, 0.f);
    Vector2 angles = Sponge::ClientCache::player.angles;

    std::vector<EntityCache> players = Sponge::ClientCache::players;
    if (players.empty())
      return;

    EntityCache target;
    float finalDist = FLT_MAX;
    float finalDiff = 370.f;
    float finalHealth = FLT_MAX;

    float aimDistance = Sponge::Settings::AimAssist::LockDistance;

    auto randomFloat = [](float min, float max)
    {
      float f = (float)rand() / RAND_MAX;
      return min + f * (max - min);
    };

    auto roundToGcd = [](float delta, float sensitivity) -> float
    {
      float f = sensitivity * 0.6f + 0.2f;
      float gcd = f * f * f * 1.2f;
      if (gcd <= 0.f)
        return delta;
      return roundf(delta / gcd) * gcd;
    };

    // Getting the target.
    for (EntityCache player : players)
    {
      // Checks need to add:
      // - Require Visibility
      // - IgnoreInvisible
      // - IgnoreFriends

      Vector3 playerHeadPos = player.pos + Vector3(0.f, player.height - 0.1f, 0.f);

      Vector2 anglesFoot = Math::GetAngles(eyePos, player.pos);
      Vector2 anglesHead = Math::GetAngles(eyePos, playerHeadPos);

      Vector2 differenceHead = Math::WrapAngleTo180(angles.Invert() - anglesHead.Invert());
      if (differenceHead.x < 0)
        differenceHead.x = -differenceHead.x;
      if (differenceHead.y < 0)
        differenceHead.y = -differenceHead.y;
      Vector2 differenceFoot = Math::WrapAngleTo180(angles.Invert() - anglesFoot.Invert());
      if (differenceFoot.x < 0)
        differenceFoot.x = -differenceFoot.x;
      if (differenceFoot.y < 0)
        differenceFoot.y = -differenceFoot.y;

      float angleYaw = angles.x - differenceHead.x;

      Vector3 diff = pos - player.pos;
      float dist = sqrt(pow(diff.x, 2.f) + pow(diff.y, 2.f) + pow(diff.z, 2.f));

      if ((abs(differenceHead.x) > Sponge::Settings::AimAssist::FOV) || dist > aimDistance)
        continue;
      ;

      switch (Sponge::Settings::AimAssist::TargetPriority)
      {
      case 0: // Closest to Crosshair
      default:
        if (finalDiff > differenceHead.x)
        {
          target = player;
          finalDiff = differenceHead.x;
        }
        break;
      case 1: // Distance
        if (finalDist > dist)
        {
          target = player;
          finalDist = dist;
        }
        break;
      case 2: // health
        if (finalHealth > player.health)
        {
          target = player;
          finalHealth = player.health;
        }
        break;
      }
    }

    if (target.name.empty())
    {
      m_target = Vector3();
      return;
    }

    Vector3 tPos = target.pos;
    Vector3 tLastPos = target.lastTickPos;

    Vector3 tHeadPos = tPos + Vector3(0.f, target.height - 0.1f, 0.f);
    Vector3 tLastHeadPos = tLastPos + Vector3(0.f, target.height - 0.1f, 0.f);

    Vector2 anglesFoot = Math::GetAngles(eyePos, tPos);
    Vector2 anglesHead = Math::GetAngles(eyePos, tHeadPos);

    Vector3 toTarget = tPos - eyePos;
    toTarget.y = 0.f;
    float toTargetLen = sqrtf(toTarget.x * toTarget.x + toTarget.z * toTarget.z);
    Vector3 toTargetNorm = toTarget / toTargetLen;

    Vector3 perp = Vector3(-toTargetNorm.z, 0.f, toTargetNorm.x);

    Vector3 tCenter = tPos + Vector3(0.f, target.height * 0.5f, 0.f);

    Vector2 anglesLeft = Math::GetAngles(eyePos, tCenter - perp * (target.width * 0.5f * (Sponge::Settings::AimAssist::Multipoint / 100.f)));
    Vector2 anglesRight = Math::GetAngles(eyePos, tCenter + perp * (target.width * 0.5f * (Sponge::Settings::AimAssist::Multipoint / 100.f)));

    Vector2 anglesCenter = Math::GetAngles(eyePos, tCenter);
    Vector2 diffToCenter = Math::WrapAngleTo180(angles.Invert() - anglesCenter.Invert());

    float halfWidthAngle = fabsf(Math::WrapAngleTo180(anglesLeft.Invert() - anglesCenter.Invert()).x);

    bool betweenLeftRight = fabsf(diffToCenter.x) <= halfWidthAngle;

    Vector2 differenceHead = Math::WrapAngleTo180(angles.Invert() - anglesHead.Invert());
    Vector2 differenceFoot = Math::WrapAngleTo180(angles.Invert() - anglesFoot.Invert());

    float offset = randomFloat(-Sponge::Settings::AimAssist::RandomYaw, Sponge::Settings::AimAssist::RandomYaw);
    if (Sponge::Settings::AimAssist::StrafeAdaptive)
    {
      if ((GetAsyncKeyState('D') & 0x8000) && !(GetAsyncKeyState('A') & 0x8000))
        offset -= randomFloat(Sponge::Settings::AimAssist::StrafeAdaptiveOffset * .5f, Sponge::Settings::AimAssist::StrafeAdaptiveOffset);
      if ((GetAsyncKeyState('A') & 0x8000) && !(GetAsyncKeyState('D') & 0x8000))
        offset -= randomFloat(Sponge::Settings::AimAssist::StrafeAdaptiveOffset * .5f, Sponge::Settings::AimAssist::StrafeAdaptiveOffset);
    }

    float yawDelta = roundToGcd((differenceHead.x + offset) / Sponge::Settings::AimAssist::Smoothness, Sponge::ClientCache::mouseSensitivity);
    float targetYaw = angles.x + yawDelta;

    Vector3 renderPos = Sponge::ClientCache::renderPosition;
    float renderPartialTicks = Sponge::ClientCache::renderPartialTicks;

    if (angles.y > anglesFoot.y || angles.y < anglesHead.y)
    {
      float pitchDeltaFoot = roundToGcd(differenceFoot.y / Sponge::Settings::AimAssist::Smoothness, Sponge::ClientCache::mouseSensitivity);
      float pitchDeltaHead = roundToGcd(differenceHead.y / Sponge::Settings::AimAssist::Smoothness, Sponge::ClientCache::mouseSensitivity);

      float targetPitchFoot = angles.y + pitchDeltaFoot;
      float targetPitchHead = angles.y + pitchDeltaHead;

      float diffFoot = fabsf(angles.y - targetPitchFoot);
      float diffHead = fabsf(angles.y - targetPitchHead);


      float targetPitch;
      if (diffFoot > diffHead)
      {
        targetPitch = targetPitchHead;
        m_target = betweenLeftRight ? Vector3() : tLastHeadPos + (tHeadPos - tLastHeadPos) * renderPartialTicks - renderPos;
      }
      else
      {
        targetPitch = targetPitchFoot;
        m_target = betweenLeftRight ? Vector3() : tLastPos + (tPos - tLastPos) * renderPartialTicks - renderPos;
      }

      targetPitch += randomFloat(-Sponge::Settings::AimAssist::RandomPitch, Sponge::Settings::AimAssist::RandomPitch);
      m_pitchInfluenced = true;

      if (betweenLeftRight)
        Sponge::SDK::minecraft->GetThePlayer().SetPitch(targetPitch);
      else
        Sponge::SDK::minecraft->GetThePlayer().SetAngles(Vector2(targetYaw, targetPitch));
    }
    else
    {
      m_pitchInfluenced = false;

      if (betweenLeftRight)
      {
        m_target = Vector3(); // no feedback, yaw is fine
      }
      else
      {
        m_target = tLastPos + (tPos - tLastPos) * renderPartialTicks - renderPos;
        Sponge::SDK::minecraft->GetThePlayer().SetYaw(targetYaw);
      }
    }
  }

  void RenderOverlay() {};
  void RenderHud()
  {
    if (Sponge::Settings::AimAssist::FOVCircle)
    {

      ImVec2 screenSize = ImGui::GetWindowSize();
      float radAimbotFov = (float)(Sponge::Settings::AimAssist::FOV * PI / 180);
      float radViewFov = (float)(Sponge::ClientCache::fov * PI / 180);
      float circleRadius = tanf(radAimbotFov / 2.f) / tanf(radViewFov / 2.f) * screenSize.x / 1.7325f;

      ImGui::GetWindowDrawList()->AddCircle(ImVec2(screenSize.x / 2.f, screenSize.y / 2.f), circleRadius, ImColor(Sponge::Gui::FloatToImVec4(Sponge::Settings::AimAssist::FOVCircleColor)), (int)(circleRadius / 3.f), 1.f);
    }

    if (Sponge::Settings::AimAssist::Feedback)
    {
      // Vector3() means there is nothing to point at
      // Load each atomic once so the whole frame uses the same snapshot
      const Vector3 target = m_target.load();
      const bool pitchInfluenced = m_pitchInfluenced.load();

      if (target == Vector3())
        return;
      ImVec2 screenSize = ImGui::GetWindowSize();

      Vector2 w2s;
      if (CameraUtils::WorldToScreen(target, w2s))
      {
        if (w2s.x == NAN)
          return;

        if (pitchInfluenced)
        {
          ImGui::GetWindowDrawList()->AddLine(ImVec2(screenSize.x / 2, screenSize.y / 2), ImVec2(w2s.x, w2s.y), ImColor(Sponge::Gui::FloatToImVec4(Sponge::Settings::AimAssist::FeedbackColor)), 1.5);
        }
        else
        {
          ImGui::GetWindowDrawList()->AddLine(ImVec2(screenSize.x / 2, screenSize.y / 2), ImVec2(w2s.x, screenSize.y / 2), ImColor(Sponge::Gui::FloatToImVec4(Sponge::Settings::AimAssist::FeedbackColor)), 1.5);
        }
      }
    }
  }
  void RenderMenu()
  {
    Sponge::Gui::Components::SliderFloat("Smoothness", &Sponge::Settings::AimAssist::Smoothness, 1.f, 90.f);
    Sponge::Gui::Components::SliderFloat("FOV", &Sponge::Settings::AimAssist::FOV, 5.f, 180.f);
    Sponge::Gui::Components::SliderFloat("Lock Distance", &Sponge::Settings::AimAssist::LockDistance, 1.f, 10.f);
    Sponge::Gui::Components::DropDown("Target Priority", Sponge::Settings::AimAssist::TargetPriorityList, &Sponge::Settings::AimAssist::TargetPriority, 3);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::SliderFloat("Random Yaw", &Sponge::Settings::AimAssist::RandomYaw, 0.f, 10.f);
    Sponge::Gui::Components::SliderFloat("Random Pitch", &Sponge::Settings::AimAssist::RandomPitch, 0.f, 1.f);
    Sponge::Gui::Components::Checkbox("Adapt to Strafing", &Sponge::Settings::AimAssist::StrafeAdaptive);
    if (Sponge::Settings::AimAssist::StrafeAdaptive)
    {
      Sponge::Gui::Components::SliderFloat("Adaptive Strafing Offset", &Sponge::Settings::AimAssist::StrafeAdaptiveOffset, 0.f, 15.f);
    }
    Sponge::Gui::Components::SliderFloat("Multipoint", &Sponge::Settings::AimAssist::Multipoint, 0.f, 100.f, "%.1f%");

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Weapon Only", &Sponge::Settings::AimAssist::WeaponOnly);
    Sponge::Gui::Components::Checkbox("Require Visibility", &Sponge::Settings::AimAssist::RequireVisibility);
    Sponge::Gui::Components::Checkbox("Require Sprint", &Sponge::Settings::AimAssist::RequireSprint);
    Sponge::Gui::Components::Checkbox("Block Check", &Sponge::Settings::AimAssist::BlockCheck);
    Sponge::Gui::Components::Checkbox("Ignore Invisible", &Sponge::Settings::AimAssist::IgnoreInvisible);
    Sponge::Gui::Components::Checkbox("Require Mouse Press", &Sponge::Settings::AimAssist::RequireMousePress);
    Sponge::Gui::Components::Checkbox("Require Mouse Movement", &Sponge::Settings::AimAssist::RequireMouseMovement);
    Sponge::Gui::Components::Checkbox("Ignore Friends", &Sponge::Settings::AimAssist::IgnoreFriends);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Feedback Line", &Sponge::Settings::AimAssist::Feedback);
    if (Sponge::Settings::AimAssist::Feedback)
    {
      Sponge::Gui::Components::ColorPicker("Feedback Line Color", Sponge::Settings::AimAssist::FeedbackColor);
    }

    Sponge::Gui::Components::Checkbox("FOV Circle", &Sponge::Settings::AimAssist::FOVCircle);
    if (Sponge::Settings::AimAssist::Feedback)
    {
      Sponge::Gui::Components::ColorPicker("FOV Circle Color", Sponge::Settings::AimAssist::FOVCircleColor);
    }
  }

  bool IsEnabled() { return Sponge::Settings::AimAssist::Enabled; }
  void SetEnabled(bool v) { Sponge::Settings::AimAssist::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::AimAssist::Enabled = !Sponge::Settings::AimAssist::Enabled;
    return Sponge::Settings::AimAssist::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::AimAssist::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::AimAssist::Key; }

private:
  std::string m_name = "Aim Assist";
  std::string m_description = "Subtly adjusts your aim toward targets to improve accuracy.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  std::atomic<Vector3> m_target{Vector3()};
  std::atomic<bool> m_pitchInfluenced{false};
};