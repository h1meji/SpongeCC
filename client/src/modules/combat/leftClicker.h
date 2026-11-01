#pragma once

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

class LeftClicker : public ModuleBase
{
public:
  void Update()
  {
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
        POINT cursorPos;
        GetCursorPos(&cursorPos);
        SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(cursorPos.x, cursorPos.y));
        m_fix = true;
      }
      return;
    }
    m_fix = false;

    long milli = static_cast<long>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count());
    if (m_lastClickTime == 0)
      m_lastClickTime = milli;
    if ((milli - m_lastClickTime) < (1000 / m_nextCps))
      return;

    std::random_device rd;
    std::mt19937 gen(rd());
    if (Sponge::Settings::LeftClicker::AdvancedMode && Sponge::Settings::LeftClicker::DropChance > 0.f)
    {
      std::uniform_real_distribution<> dropDist(0.0, 100.0);
      m_shouldDrop = dropDist(gen) < Sponge::Settings::LeftClicker::DropChance;
    }
    else
    {
      m_shouldDrop = false;
    }

    if (Sponge::Settings::LeftClicker::AdvancedMode && Sponge::Settings::LeftClicker::SpikeChance > 0.f)
    {
      std::uniform_real_distribution<> spikeDist(0.0, 100.0);
      m_shouldSpike = spikeDist(gen) < Sponge::Settings::LeftClicker::SpikeChance;
    }
    else
    {
      m_shouldSpike = false;
    }

    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
    {
      if (m_shouldDrop)
      {
        m_lastClickTime = milli;
        return;
      }

      POINT pos_cursor;
      GetCursorPos(&pos_cursor);
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(pos_cursor.x, pos_cursor.y));
      SendMessage(Sponge::Gui::windowHandle, WM_LBUTTONUP, 0, MAKELPARAM(pos_cursor.x, pos_cursor.y));

      m_lastClickTime = milli;

      float multiplier = Sponge::ClientCache::isInInventory ? Sponge::Settings::LeftClicker::InventoryMultiplier : 1.0f;
      float minCps = Sponge::Settings::LeftClicker::MinCps * multiplier;
      float maxCps = Sponge::Settings::LeftClicker::MaxCps * multiplier;

      if (Sponge::Settings::LeftClicker::AdvancedMode)
      {
        if (m_shouldSpike)
          maxCps = (std::min)(maxCps * Sponge::Settings::LeftClicker::SpikeMultiplier, 25.0f);

        if (Sponge::Settings::LeftClicker::Kurtosis > 0.f)
        {
          float meanCps = (minCps + maxCps) / 2.f;
          if (m_normalCps == 0.f || std::abs(Sponge::Settings::LeftClicker::Kurtosis - m_lastKurtosisValue) > .1f)
          {
            std::normal_distribution<float> normalDist(meanCps, (maxCps - minCps) / (4.0f + Sponge::Settings::LeftClicker::Kurtosis * 2.0f));
            m_normalCps = normalDist(gen);
            m_lastKurtosisValue = Sponge::Settings::LeftClicker::Kurtosis;
          }

          std::normal_distribution<float> walkDist(0.0f, 0.5f);
          m_normalCps += walkDist(gen);

          m_normalCps = std::max<float>(minCps, std::min<float>(maxCps, m_normalCps));
          m_nextCps = static_cast<int>(m_normalCps);
        }
        else
        {
          std::uniform_int_distribution<> distrib(minCps, maxCps);
          m_nextCps = distrib(gen);
        }

        if (Sponge::Settings::LeftClicker::BurstEnabled)
        {
          std::uniform_real_distribution<> burstChanceDist(0.0, 100.0);
          if (burstChanceDist(gen) < Sponge::Settings::LeftClicker::BurstChance)
          {
            float meanCps = (Sponge::Settings::LeftClicker::MinCps + Sponge::Settings::LeftClicker::MaxCps) / 2.f;
            m_nextCps = static_cast<int>(meanCps * multiplier);
          }
        }
      }
      else
      {
        std::uniform_int_distribution<> distrib(minCps, maxCps);
        m_nextCps = distrib(gen);
      }

      // sword block check here!
    }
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
  void SetEnabled(bool v) { Sponge::Settings::LeftClicker::Enabled = v; }
  bool Toggle()
  {
    Sponge::Settings::LeftClicker::Enabled = !Sponge::Settings::LeftClicker::Enabled;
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

  long m_lastClickTime = 0;
  int m_nextCps = 10;
  bool m_shouldDrop = false;
  bool m_shouldSpike = false;

  float m_normalCps = 0.0f;
  float m_lastKurtosisValue = 0.0f;

  bool m_fix = false;
};