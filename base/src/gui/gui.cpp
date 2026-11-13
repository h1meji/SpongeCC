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
  if (initialized)
  {
    teardownRequested = true;

    auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(1);
    while (!teardownDone && std::chrono::steady_clock::now() < deadline)
      std::this_thread::sleep_for(std::chrono::milliseconds(1));

    if (!teardownDone)
      LOG_WARNING("Render thread did not tear down the GUI in time, leaking the GL context");
  }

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
  if (original_wndProc)
    SetWindowLongPtr(windowHandle, GWLP_WNDPROC, (LONG_PTR)original_wndProc);

  MH_DisableHook(MH_ALL_HOOKS);
  MH_RemoveHook(MH_ALL_HOOKS);
  MH_Uninitialize();

  LOG_INFO("Hooks uninstalled");
}

void Sponge::Gui::TeardownOnRenderThread(HDC hdc)
{
  if (!initialized)
    return;

  HGLRC gameContext = wglGetCurrentContext();

  wglMakeCurrent(hdc, menuGLContext);
  ImGui_ImplOpenGL2_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext(imGuiContext);
  imGuiContext = nullptr;

  wglMakeCurrent(hdc, gameContext);
  wglDeleteContext(menuGLContext);
  menuGLContext = nullptr;

  initialized = false;
}

void Sponge::Gui::SetupImGuiStyle()
{
}
