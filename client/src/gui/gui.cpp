#include "gui.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/hooks/wglSwapBuffers.h"

bool Sponge::Gui::Initialize()
{
  if (initialized)
    return true;

  if (!InstallHooks())
  {
    LOG_ERROR("Failed to install hooks");
    return false;
  }

  LOG_INFO("Gui initialized");
  return true;
}

void Sponge::Gui::Shutdown()
{
  if (!initialized)
    return;

  UninstallHooks();

  LOG_INFO("Gui shutdown");
}

bool Sponge::Gui::InstallHooks()
{
  if (MH_Initialize() != MH_OK)
  {
    LOG_ERROR("Failed to initialize MinHook");
    return false;
  }

  // wglSwapBuffers
  HMODULE opengl32_hModule = GetModuleHandleA("opengl32.dll");
  if (!opengl32_hModule)
  {
    LOG_ERROR("Failed to get handle for \"opengl32.dll\"");
    return false;
  }

  LPVOID wglSwapBuffers = (LPVOID)GetProcAddress(opengl32_hModule, "wglSwapBuffers");
  if (!wglSwapBuffers)
  {
    LOG_ERROR("Failed to get address for \"wglSwapBuffers\"");
    return false;
  }

  if (MH_CreateHook(wglSwapBuffers, (LPVOID)hooked_wglSwapBuffers, (LPVOID *)&original_wglSwapBuffers) != MH_OK)
  {
    LOG_ERROR("Failed to create hook for \"wglSwapBuffers\"");
    return false;
  }

  if (MH_EnableHook(wglSwapBuffers) != MH_OK)
  {
    LOG_ERROR("Failed to enable hook for \"wglSwapBuffers\"");
    return false;
  }

  LOG_INFO("Hooked \"wglSwapBuffers\" successfully");
  return true;
}

void Sponge::Gui::UninstallHooks()
{
  // Unhook wndProc
  SetWindowLongPtr(windowHandle, GWLP_WNDPROC, (LONG_PTR)original_wndProc);

  MH_DisableHook(MH_ALL_HOOKS);
  MH_RemoveHook(MH_ALL_HOOKS);
  MH_Uninitialize();

  wglMakeCurrent(deviceContext, originalGLContext);
  wglDeleteContext(menuGLContext);

  LOG_INFO("Hooks uninstalled");
}

void Sponge::Gui::SetupImGuiStyle()
{
  ImGuiStyle &style = ImGui::GetStyle();
  ImVec4 *colors = style.Colors;

  style.WindowRounding = 10.f;
  style.WindowPadding = ImVec2(10.f, 10.f);

  colors[ImGuiCol_WindowBg] = ImVec4(0.f, 0.f, 0.f, .8f);
  colors[ImGuiCol_Text] = ImVec4(1.f, 1.f, 1.f, 1.f);
}
