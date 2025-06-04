#pragma once

#include <mutex>

#include <windows.h>

namespace Sponge::Gui
{
  inline std::once_flag initializeFlag;

  typedef bool(__stdcall *template_wglSwapBuffers)(HDC hdc);
  template_wglSwapBuffers original_wglSwapBuffers = nullptr;

  bool __stdcall hooked_wglSwapBuffers(_In_ HDC hdc)
  {
    return original_wglSwapBuffers(hdc);
  }
}