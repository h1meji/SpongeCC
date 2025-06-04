#pragma once

#include <windows.h>

#include <imgui/imgui.h>

namespace Sponge::Gui
{
  extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

  typedef LRESULT(__stdcall* template_wndProc)(HWND, UINT, WPARAM, LPARAM);
  template_wndProc original_wndProc = nullptr;

  LRESULT __stdcall hooked_wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
  {
    return CallWindowProc(original_wndProc, hwnd, msg, wParam, lParam);
  }
}