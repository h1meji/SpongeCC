#include "gui.h"
#include "pch.h"

#include "util/logger.h"

#include "gui/hooks/wglSwapBuffers.h"

void Sponge::Gui::Initialize()
{
  if (initialized)
    return;

  if (!InstallHooks())
  {
    LOG_ERROR("Failed to install hooks.");
    return;
  }

  initialized = true;
  LOG_INFO("Gui initialized.");
}

void Sponge::Gui::Shutdown()
{
  if (!initialized)
    return;

  UninstallHooks();

  initialized = false;
  LOG_INFO("Gui shutdown.");
}

bool Sponge::Gui::InstallHooks()
{
    if (MH_Initialize() != MH_OK)
  {
    LOG_ERROR("Failed to initialize MinHook.");
    return false;
  }

  // wglSwapBuffers
  HMODULE opengl32_hModule = GetModuleHandleA("opengl32.dll");
  if (!opengl32_hModule)
  {
    LOG_ERROR("Failed to get handle for \"opengl32.dll\".");
    return false;
  }

  LPVOID wglSwapBuffers = (LPVOID)GetProcAddress(opengl32_hModule, "wglSwapBuffers");
  if (!wglSwapBuffers)
  {
    LOG_ERROR("Failed to get address for \"wglSwapBuffers\".");
    return false;
  }

  if (MH_CreateHook(wglSwapBuffers, (LPVOID)Sponge::Gui::hooked_wglSwapBuffers, (LPVOID *)&Sponge::Gui::original_wglSwapBuffers) != MH_OK)
  {
    LOG_ERROR("Failed to create hook for \"wglSwapBuffers\".");
    return false;
  }

  if (MH_EnableHook(wglSwapBuffers) != MH_OK)
  {
    LOG_ERROR("Failed to enable hook for \"wglSwapBuffers\".");
    return false;
  }

  LOG_INFO("Hooked \"wglSwapBuffers\" successfully.");
  return true;
}

void Sponge::Gui::UninstallHooks()
{
  MH_DisableHook(MH_ALL_HOOKS);
  MH_RemoveHook(MH_ALL_HOOKS);
  MH_Uninitialize();

  LOG_INFO("Hooks uninstalled.");
}