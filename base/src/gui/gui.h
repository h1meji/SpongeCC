#pragma once

#include <windows.h>
#include <atomic>

#include <imgui/imgui.h>

namespace Sponge::Gui
{
  inline std::atomic<bool> initialized(false);
  inline std::atomic<bool> menuOpen(false); // also read by SDL's input thread (util/sdlInput.cpp)

  inline int menuKey = VK_INSERT; // Default key to open the menu

  bool Initialize();
  void Shutdown();

  void RenderMenu();
  void RenderHud();
  void RenderOverlay();
  void RenderHookTester();

  bool InstallHooks();
  void UninstallHooks();
  void TeardownOnRenderThread(HDC hdc);

  void SetupImGuiStyle();

  inline HWND windowHandle = nullptr;
  inline HDC deviceContext = nullptr;

  inline HGLRC originalGLContext = nullptr;
  inline HGLRC menuGLContext = nullptr;
  inline ImGuiContext* imGuiContext = nullptr;

  inline std::atomic<int> inside_hook{0};
  struct HookGuard
  {
    HookGuard() { inside_hook++; }
    ~HookGuard() { inside_hook--; }
  };

  inline std::atomic<bool> teardownRequested{false};
  inline std::atomic<bool> teardownDone{false};
}