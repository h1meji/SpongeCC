#pragma once

#include "modules/moduleBase.h"
#include "gui/gui.h"
#include "sdk/clientCache.h"
#include "util/keys.h"
#include "config/settings.h"
#include "gui/components.h"
#include "java/hook/javaHook.h"
#include "sdk/java/lang/String.h"

std::string GetClientBrand();

class ClientBrandChanger : public ModuleBase
{
public:
  void Update() {};

  void RenderOverlay() {};
  void RenderHud() {};
  void RenderMenu()
  {
    Sponge::Gui::Components::DropDown("Mode", Sponge::Settings::ClientBrandChanger::PresetList, &Sponge::Settings::ClientBrandChanger::PresetListIndex, 4);
    if (Sponge::Settings::ClientBrandChanger::PresetListIndex == 3) // Custom
    {
      Sponge::Gui::Components::TextInput("Brand Name", "vanilla", Sponge::Settings::ClientBrandChanger::BrandName, IM_ARRAYSIZE(Sponge::Settings::ClientBrandChanger::BrandName), ImGuiInputTextFlags_CharsNoBlank);
    }
  }

  bool IsEnabled() { return Sponge::Settings::ClientBrandChanger::Enabled; }
  void SetEnabled(bool v)
  {
    Sponge::Settings::ClientBrandChanger::Enabled = v;

    if (v)
    {
        handle = Sponge::JavaHook::Hook("net/minecraft/client/ClientBrandRetriever", "getClientModName", "()Ljava/lang/String;", [](Sponge::JavaHook::CallContext &ctx) {
            std::string brand = GetClientBrand();
            jobject brandString = String(brand).GetInstance();

            jvalue val;
            val.l = brandString;

            ctx.SetReturnValue(val);
        });
    }
    else
    {
        Sponge::JavaHook::Unhook(handle);
    }
  }

  bool Toggle()
  {
    Sponge::Settings::ClientBrandChanger::Enabled = !Sponge::Settings::ClientBrandChanger::Enabled;

    if (Sponge::Settings::ClientBrandChanger::Enabled)
    {
        handle = Sponge::JavaHook::Hook("net/minecraft/client/ClientBrandRetriever", "getClientModName", "()Ljava/lang/String;", [](Sponge::JavaHook::CallContext &ctx) {
            std::string brand = GetClientBrand();
            
            jobject brandString = String(brand).GetInstance();

            jvalue val;
            val.l = brandString;

            ctx.SetReturnValue(val);
        });
    }
    else
    {
        Sponge::JavaHook::Unhook(handle);
    }

    return Sponge::Settings::ClientBrandChanger::Enabled;
  }

  std::string GetName() { return m_name; }
  std::string GetDescription() { return m_description; }
  Sponge::Modules::Category GetCategory() { return m_category; }
  int GetKey() { return Sponge::Settings::ClientBrandChanger::Key; }
  int* GetKeyPtr() { return &Sponge::Settings::ClientBrandChanger::Key; }

private:
  std::string m_name = "Client Brand Changer";
  std::string m_description = "Changes the client brand displayed in the game and on servers.";
  Sponge::Modules::Category m_category = Sponge::Modules::Category::UTIL;

  int handle;
};

inline std::string GetClientBrand()
{
  if (Sponge::Settings::ClientBrandChanger::Enabled)
  {
    if (Sponge::Settings::ClientBrandChanger::PresetListIndex == 3) // Custom
      return Sponge::Settings::ClientBrandChanger::BrandName;
    else
    {
      switch (Sponge::Settings::ClientBrandChanger::PresetListIndex)
      {
      case 0: // Vanilla
        return "vanilla";
      case 1: // Forge
        return "forge/fml";
      case 2: // Lunar
        return "lunarclient";
      default:
        return "vanilla";
      }
    }
  }
  else
    return "vanilla";
}