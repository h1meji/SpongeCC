#pragma once

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"

#include "sdk/net/minecraft/item/Item.h"
#include "sdk/net/minecraft/init/Items.h"

class Weapons : public ModuleBase
{
public:
  // The menu renders on the game thread where we can't call into java, so grab every item name up front.
  Weapons()
  {
    for (Item item : Items::GetAllItems())
    {
      std::string unlocalized = item.GetUnlocalizedName();
      if (unlocalized.empty() || FindCached(unlocalized) != nullptr)
        continue;

      std::string localized = item.GetLocalizedName();
      if (localized.empty())
        localized = unlocalized;
      m_items.push_back({unlocalized, localized, Lower(unlocalized), Lower(localized)});
    }

    std::sort(m_items.begin(), m_items.end(), [](const CachedItem &a, const CachedItem &b)
              { return a.localized < b.localized; });
  }

  void Update() {}

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    namespace WeaponSettings = Sponge::Settings::Weapons;
    namespace Components = Sponge::Gui::Components;

    int count = Count();

    // ---------- current weapons ----------
    Components::SectionTitle(("Weapons (" + std::to_string(count) + "/" + std::to_string(WeaponSettings::MaxItems) + ")").c_str());

    BeginList("weapons_list", 140.f);

    if (count == 0)
      Components::Description("No weapons yet, add some below.");

    int removeIndex = -1;
    for (int i = 0; i < count; i++)
    {
      ImGui::PushID(i);
      const CachedItem *cached = FindCached(WeaponSettings::Items[i]);
      if (ItemRow(WeaponSettings::Items[i], cached ? cached->localized.c_str() : WeaponSettings::Items[i], "x"))
        removeIndex = i;
      ImGui::PopID();
    }

    EndList();

    if (removeIndex != -1)
      Remove(removeIndex);

    if (count > 0 && Components::Button("Clear All"))
      memset(WeaponSettings::Items, 0, sizeof(WeaponSettings::Items));

    Components::HorizontalSeperator();

    // ---------- add weapons ----------
    Components::SectionTitle("Add Weapon");
    Components::TextInput("Search", "Search items...", m_search, sizeof(m_search));

    BeginList("weapons_search", 180.f);

    if (count >= WeaponSettings::MaxItems)
      Components::Description("Weapon list is full, remove one first.");
    else
    {
      std::string query = Lower(m_search);
      int shown = 0;

      for (const CachedItem &item : m_items)
      {
        if (Contains(item.unlocalized.c_str()))
          continue;

        if (!query.empty() && item.localizedLower.find(query) == std::string::npos && item.unlocalizedLower.find(query) == std::string::npos)
          continue;

        ImGui::PushID(item.unlocalized.c_str());
        if (ItemRow(item.unlocalized.c_str(), item.localized.c_str(), "+"))
          Add(item.unlocalized.c_str());
        ImGui::PopID();
        shown++;
      }

      if (shown == 0)
        Components::Description(m_items.empty() ? "Item list is unavailable." : "No items found.");
    }

    EndList();
  }

  bool IsEnabled() { return false; }
  void SetEnabled(bool) {}
  bool Toggle() { return false; }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return 0x0; }
  int *GetKeyPtr() { return nullptr; }

public:
  static bool IsWeapon(Item item)
  {
    std::string name = item.GetUnlocalizedName();
    return !name.empty() && Contains(name.c_str());
  }

  static bool IsHoldingWeapon()
  {
    const std::string &name = Sponge::ClientCache::GetHandItemName();
    return !name.empty() && Contains(name.c_str());
  }

private:
  struct CachedItem
  {
    std::string unlocalized;
    std::string localized;

    // for the search box
    std::string unlocalizedLower;
    std::string localizedLower;
  };

  std::string m_name = "Weapons";
  std::string m_description = "Select items that you would consider weapons.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::SETTINGS;

  std::vector<CachedItem> m_items; // every item in the game, sorted by display name
  char m_search[64] = "";

  //
  // List helpers, the list ends at the first empty entry
  //
  static int Count()
  {
    int i = 0;
    while (i < Sponge::Settings::Weapons::MaxItems && Sponge::Settings::Weapons::Items[i][0])
      i++;
    return i;
  }

  static bool Contains(const char *name)
  {
    for (int i = 0; i < Sponge::Settings::Weapons::MaxItems && Sponge::Settings::Weapons::Items[i][0]; i++)
      if (strcmp(name, Sponge::Settings::Weapons::Items[i]) == 0)
        return true;
    return false;
  }

  static void Add(const char *name)
  {
    int count = Count();
    if (count >= Sponge::Settings::Weapons::MaxItems || Contains(name))
      return;

    snprintf(Sponge::Settings::Weapons::Items[count], Sponge::Settings::Weapons::MaxNameLength, "%s", name);
  }

  // shifts everything after the removed entry up so the list has no gaps
  static void Remove(int index)
  {
    int count = Count();
    if (index < 0 || index >= count)
      return;

    for (int i = index; i < count - 1; i++)
      memcpy(Sponge::Settings::Weapons::Items[i], Sponge::Settings::Weapons::Items[i + 1], Sponge::Settings::Weapons::MaxNameLength);

    memset(Sponge::Settings::Weapons::Items[count - 1], 0, Sponge::Settings::Weapons::MaxNameLength);
  }

  static std::string Lower(std::string s)
  {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c)
                   { return (char)std::tolower(c); });
    return s;
  }

  const CachedItem *FindCached(const std::string &unlocalized) const
  {
    for (const CachedItem &item : m_items)
      if (item.unlocalized == unlocalized)
        return &item;
    return nullptr;
  }

  //
  // UI helpers
  //
  void BeginList(const char *id, float height)
  {
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 4.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 4.f);
    ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, ImVec4(0.f, 0.f, 0.f, 0.f));
    ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, ImGui::GetStyleColorVec4(ImGuiCol_Separator));
    ImGui::PushStyleColor(ImGuiCol_Border, ImGui::GetStyleColorVec4(ImGuiCol_Separator));
    ImGui::BeginChild(id, ImVec2(Sponge::Gui::Components::RowRight() - ImGui::GetCursorPosX(), height), ImGuiChildFlags_Borders);
  }

  void EndList()
  {
    ImGui::EndChild();
    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    ImGui::Dummy(ImVec2(0.f, 2.f));
  }

  // display name with the unlocalized name dimmed next to it, and a small button on the right; returns true when the button is pressed
  bool ItemRow(const char *unlocalized, const char *display, const char *buttonLabel)
  {
    namespace Components = Sponge::Gui::Components;

    float buttonWidth = ImGui::GetFrameHeight();
    float right = ImGui::GetWindowWidth() - ImGui::GetStyle().WindowPadding.x - 4.f;

    ImGui::AlignTextToFramePadding();
    Components::ColoredText(display, Sponge::Settings::Style::TextColor);

    float dimCol[4] = {0.655f, 0.655f, 0.655f, 1.f};
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 3.f);
    Components::ColoredText(unlocalized, dimCol, Sponge::Gui::Fonts::JetBrains10);

    ImGui::SameLine(right - buttonWidth);
    bool pressed = ImGui::Button(buttonLabel, ImVec2(buttonWidth, 0.f));
    if (ImGui::IsItemHovered())
      ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);

    return pressed;
  }
};
