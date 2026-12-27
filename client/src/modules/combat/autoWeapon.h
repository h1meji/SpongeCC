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

class AutoWeapon : public ModuleBase
{
public:
  void Update()
  {
    if (!Sponge::ClientCache::isInGame || Sponge::Gui::menuOpen)
      return;
    if (!Sponge::ClientCache::isLookingAtEntity)
      return;
    if (!(GetAsyncKeyState(VK_LBUTTON) & 0x8000))
      return;
    if (Weapons::IsHoldingWeapon())
      return;

    // Find the best weapon in the hotbar
    const std::vector<ItemStack> &inventory = Sponge::ClientCache::GetInventoryItems();
    int bestSlot = -1;
    for (int i = 0; i < 9 && i < (int)inventory.size(); i++)
    {
      ItemStack stack = inventory[i];
      if (stack.GetInstance() == nullptr)
        continue;

      Item item = stack.GetItem();
      if (!Weapons::IsWeapon(item))
        continue;
      
      bestSlot = i;
      break;
    }

    if (bestSlot != -1)
      Sponge::SDK::minecraft->GetThePlayer().GetInventoryPlayer().SetCurrentItem(bestSlot);
  }

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    
  }

  bool IsEnabled() { return Sponge::Settings::AutoWeapon::Enabled; }
  void SetEnabled(bool v)
  {
    Sponge::Settings::AutoWeapon::Enabled = v;
  }
  bool Toggle()
  {
    SetEnabled(!Sponge::Settings::AutoWeapon::Enabled);
    return Sponge::Settings::AutoWeapon::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::AutoWeapon::Key; }
  int *GetKeyPtr() { return &Sponge::Settings::AutoWeapon::Key; }

private:
  std::string m_name = "Auto Weapon";
  std::string m_description = "Automatically switches to the best weapon in your hotbar when you attack an entity.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::COMBAT;
};