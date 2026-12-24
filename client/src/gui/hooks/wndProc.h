#pragma once

#include <windows.h>

#include <imgui/imgui.h>
#include <imgui/imgui_impl_win32.h>

#include "gui/gui.h"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Sponge::Gui
{
  typedef LRESULT(__stdcall *template_wndProc)(HWND, UINT, WPARAM, LPARAM);
  inline template_wndProc original_wndProc = nullptr;

  LRESULT __stdcall hooked_wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
  {
    HookGuard guard;

    if (msg == WM_KEYDOWN)
    {
      if (wParam == (WPARAM)menuKey)
      {
        if (menuOpen) MoveCursorToCenter(true);
        menuOpen = !menuOpen;
      }

      if (wParam == VK_ESCAPE && menuOpen)
      {
        MoveCursorToCenter(true);
        menuOpen = false;
      }
    }

    if (menuOpen && initialized)
    {
      ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
      return 1;
    }

    return CallWindowProc(original_wndProc, hwnd, msg, wParam, lParam);
  }
}