#pragma once

#include <algorithm>
#include <chrono>
#include <random>

#include <windows.h>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"
#include "modules/settings/weapons.h"
#include "util/sdlInput.h"

class LeftClicker : public ModuleBase
{
public:
  void Update()
  {
    using Clock = std::chrono::steady_clock;
    Clock::time_point now = Clock::now();

    // A click that is still held down gets released on time, whatever happens below
    if (m_holding)
    {
      if (now < m_releaseAt)
        return;
      Release();
    }

    if (!Sponge::ClientCache::isInGame || Sponge::Gui::menuOpen)
      return;

    if (Sponge::ClientCache::isInGui && !(Sponge::Settings::LeftClicker::AllowInInventory && Sponge::ClientCache::isInInventory))
      return;
    if (Sponge::Settings::LeftClicker::WeaponOnly && !Weapons::IsWeapon(Sponge::ClientCache::handItem.GetItem()))
      return;

    if (Sponge::Settings::LeftClicker::BlockCheck && Sponge::ClientCache::isLookingAtBlock)
    {
      if ((GetAsyncKeyState(VK_LBUTTON) & 0x8000) && !m_fix)
      {
        Press();
        m_fix = true;
      }
      return;
    }
    m_fix = false;

    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
      return;

    if (now < m_nextClick)
      return;

    float delayMs = NextDelayMs();
    m_nextClick = now + std::chrono::microseconds(static_cast<long long>(delayMs * 1000.f));

    // Dropped click: skip this one, the gap becomes twice as long
    if (Sponge::Settings::LeftClicker::AdvancedMode && Chance(Sponge::Settings::LeftClicker::DropChance))
      return;

    Press();

    // Hold the button for part of the interval instead of releasing instantly
    std::uniform_real_distribution<float> holdDist(.2f, .45f);
    float holdMs = (std::max)(delayMs * holdDist(m_gen), 8.f);
    m_releaseAt = now + std::chrono::microseconds(static_cast<long long>(holdMs * 1000.f));
    m_holding = true;

    // sword block check here!
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::RangeInt("CPS", &Sponge::Settings::LeftClicker::MinCps, &Sponge::Settings::LeftClicker::MaxCps, 1, 30);

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Block Check", &Sponge::Settings::LeftClicker::BlockCheck);
    // Sponge::Gui::Components::Checkbox("Auto Block", &Sponge::Settings::LeftClicker::AutoBlock);
    Sponge::Gui::Components::Checkbox("Weapon Only", &Sponge::Settings::LeftClicker::WeaponOnly);
    Sponge::Gui::Components::Checkbox("Allow In Inventory", &Sponge::Settings::LeftClicker::AllowInInventory);
    if (Sponge::Settings::LeftClicker::AllowInInventory)
    {
      Sponge::Gui::Components::SliderFloat("Inventory Multiplier", &Sponge::Settings::LeftClicker::InventoryMultiplier, 1.f, 10.f);
    }

    Sponge::Gui::Components::HorizontalSeperator();

    Sponge::Gui::Components::Checkbox("Advanced Mode", &Sponge::Settings::LeftClicker::AdvancedMode);
    if (Sponge::Settings::LeftClicker::AdvancedMode)
    {
      Sponge::Gui::Components::SliderFloat("Drop Chance", &Sponge::Settings::LeftClicker::DropChance, 0.f, 20.f);
      Sponge::Gui::Components::SliderFloat("Spike Chance", &Sponge::Settings::LeftClicker::SpikeChance, 0.f, 30.f);
      if (Sponge::Settings::LeftClicker::SpikeChance > 0.f)
      {
        Sponge::Gui::Components::SliderFloat("Spike Multiplier", &Sponge::Settings::LeftClicker::SpikeMultiplier, 0.f, 3.f);
      }
      Sponge::Gui::Components::SliderFloat("Kurtosis", &Sponge::Settings::LeftClicker::Kurtosis, 0.f, 5.f);
      Sponge::Gui::Components::Checkbox("Burst Pattern", &Sponge::Settings::LeftClicker::BurstEnabled);
      if (Sponge::Settings::LeftClicker::BurstEnabled)
      {
        Sponge::Gui::Components::SliderFloat("Burst Chance", &Sponge::Settings::LeftClicker::BurstChance, 5.f, 40.f);
      }
    }
  }

  bool IsEnabled() { return Sponge::Settings::LeftClicker::Enabled; }
  void SetEnabled(bool v)
  {
    Sponge::Settings::LeftClicker::Enabled = v;
    if (!v && m_holding)
      Release();
  }
  bool Toggle()
  {
    SetEnabled(!Sponge::Settings::LeftClicker::Enabled);
    return Sponge::Settings::LeftClicker::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::LeftClicker::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::LeftClicker::Key; }

private:
  std::string m_name = "Left Clicker";
  std::string m_description = "Automatically spams left mouse clicks at a set speed.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;

  std::mt19937 m_gen{std::random_device{}()};

  std::chrono::steady_clock::time_point m_nextClick;
  std::chrono::steady_clock::time_point m_releaseAt;
  bool m_holding = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;

  bool Chance(float percent)
  {
    if (percent <= 0.f)
      return false;
    std::uniform_real_distribution<float> dist(0.f, 100.f);
    return dist(m_gen) < percent;
  }

  // SDL3 clients (OneClient) ignore window message clicks, they get the click through SDL's event queue instead
  void Press()
  {
    if (Sponge::SdlInput::SendMouseButton(Sponge::SdlInput::Button::Left, true))
      return;

    POINT pos_cursor;
    GetCursorPos(&pos_cursor);
    SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pos_cursor.x, pos_cursor.y));
  }

  void Release()
  {
    m_holding = false;
    if (Sponge::SdlInput::SendMouseButton(Sponge::SdlInput::Button::Left, false))
      return;

    POINT pos_cursor;
    GetCursorPos(&pos_cursor);
    SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONUP, 0, MAKELPARAM(pos_cursor.x, pos_cursor.y));
  }

  // Time until the next click, as a continuous value (not 1000 / int cps)
  float NextDelayMs()
  {
    float multiplier = Sponge::ClientCache::isInInventory ? Sponge::Settings::LeftClicker::InventoryMultiplier : 1.0f;
    float minCps = Sponge::Settings::LeftClicker::MinCps * multiplier;
    float maxCps = (std::max)(Sponge::Settings::LeftClicker::MaxCps * multiplier, minCps);
    float range = maxCps - minCps;

    float cps;
    if (!Sponge::Settings::LeftClicker::AdvancedMode || Sponge::Settings::LeftClicker::Kurtosis <= 0.f)
    {
      std::uniform_real_distribution<float> dist(minCps, maxCps);
      cps = range > 0.f ? dist(m_gen) : minCps;
    }
    else
    {
      // Random walk around the mean; higher kurtosis keeps it closer to the center
      float meanCps = (minCps + maxCps) / 2.f;
      float spread = range / (4.0f + Sponge::Settings::LeftClicker::Kurtosis * 2.0f);
      if (m_normalCps == 0.f || std::abs(Sponge::Settings::LeftClicker::Kurtosis - m_lastKurtosisValue) > .1f)
      {
        std::normal_distribution<float> normalDist(meanCps, (std::max)(spread, .01f));
        m_normalCps = normalDist(m_gen);
        m_lastKurtosisValue = Sponge::Settings::LeftClicker::Kurtosis;
      }

      std::normal_distribution<float> walkDist(0.0f, .5f);
      m_normalCps += walkDist(m_gen);
      m_normalCps += (meanCps - m_normalCps) * .05f; // drift back toward the mean

      // Reflect off the bounds instead of clamping, so values don't pile up on min/max
      if (range > 0.f)
      {
        for (int i = 0; i < 4 && (m_normalCps < minCps || m_normalCps > maxCps); i++)
        {
          if (m_normalCps < minCps)
            m_normalCps = 2.f * minCps - m_normalCps;
          if (m_normalCps > maxCps)
            m_normalCps = 2.f * maxCps - m_normalCps;
        }
        m_normalCps = std::clamp(m_normalCps, minCps, maxCps);
      }
      else
      {
        m_normalCps = minCps;
      }
      cps = m_normalCps;
    }

    if (Sponge::Settings::LeftClicker::AdvancedMode)
    {
      if (Chance(Sponge::Settings::LeftClicker::SpikeChance))
        cps = (std::min)(cps * Sponge::Settings::LeftClicker::SpikeMultiplier, 25.0f);

      // Burst: a short run near the mean, with some spread instead of one exact value
      if (Sponge::Settings::LeftClicker::BurstEnabled && Chance(Sponge::Settings::LeftClicker::BurstChance))
      {
        std::normal_distribution<float> burstDist((minCps + maxCps) / 2.f, (std::max)(range * .1f, .3f));
        cps = burstDist(m_gen);
      }
    }

    cps = std::clamp(cps, 1.f, 30.f);

    // Per-click noise, slightly right-skewed like human timing
    std::lognormal_distribution<float> noise(0.f, .08f);
    return (1000.f / cps) * noise(m_gen);
  }

  bool m_fix = false;
};