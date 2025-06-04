#pragma once

namespace Sponge::Gui
{
  inline bool initialized = false;
  inline bool menuOpen = false;

  void Initialize();
  void Shutdown();

  void RenderMenu();
  void RenderHud();
  void RenderOverlay();

  bool InstallHooks();
  void UninstallHooks();
}