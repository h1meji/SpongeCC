#pragma once

#include <windows.h>
#include <atomic>

#include <imgui/imgui.h>

#include "sdk/sdk.h"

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

  bool InstallHooks();
  void UninstallHooks();
  void TeardownOnRenderThread(HDC hdc);

  void SetupImGuiStyle();
  void ApplyStyleSettings(); // pushes Settings::Style (rounding + colors) into the ImGui style

  inline HWND windowHandle = nullptr;
  inline HDC deviceContext = nullptr;

  inline HGLRC originalGLContext = nullptr;
  inline HGLRC menuGLContext = nullptr;
  inline ImGuiContext *imGuiContext = nullptr;

  inline std::atomic<int> inside_hook{0};
  struct HookGuard
  {
    HookGuard() { inside_hook++; }
    ~HookGuard() { inside_hook--; }
  };

  inline std::atomic<bool> teardownRequested{false};
  inline std::atomic<bool> teardownDone{false};

  inline bool IsBindingKey = false;

  inline float NormalizeRGB(int n) { return n / 255.f; }
  inline int DenormalizeRGB(float n) { return n * 255; }
  inline ImVec4 NormalizeRGB(int r, int g, int b, int a = 255) { return ImVec4(NormalizeRGB(r), NormalizeRGB(g), NormalizeRGB(b), NormalizeRGB(a)); }

  inline ImVec4 FloatToImVec4(float *col) { return ImVec4{col[0], col[1], col[2], col[3]}; }

  inline void MoveCursorToCenter(bool checkInGame)
  {
    if (checkInGame && SDK::minecraft->IsInGui())
      return;

    RECT clientRect;
    if (GetClientRect(windowHandle, &clientRect))
    {
      // Calculate the center of the client area
      int clientCenterX = (clientRect.right - clientRect.left) / 2;
      int clientCenterY = (clientRect.bottom - clientRect.top) / 2;

      // Create a POINT to hold the center in client coordinates
      POINT clientCenterPoint = {clientCenterX, clientCenterY};

      // Convert client coordinates to screen coordinates
      ClientToScreen(windowHandle, &clientCenterPoint);

      // Move the cursor to the center of the client area
      SetCursorPos(clientCenterPoint.x, clientCenterPoint.y);
    }
  }

  namespace Fonts
  {
    inline ImFont *JetBrains8;
    inline ImFont *JetBrains10;
    inline ImFont *JetBrains12;
    inline ImFont *JetBrains14;
    inline ImFont *JetBrains16;

    inline ImVec2 CalcTextSize(ImFont *font, float size, const char *text)
    {
      return font->CalcTextSizeA(size + 4, FLT_MAX, 0.0f, text);
    }
  }
}