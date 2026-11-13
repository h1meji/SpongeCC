#include "gui.h"
#include "pch.h"

#include "util/logger.h"
#include "gui/hooks/wglSwapBuffers.h"
#include "config/settings.h"
#include "assets/fonts/jetbrains.h"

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

  // Clearup the fonts
  Fonts::JetBrains8 = nullptr;
  Fonts::JetBrains10 = nullptr;
  Fonts::JetBrains12 = nullptr;
  Fonts::JetBrains14 = nullptr;
  Fonts::JetBrains16 = nullptr;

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
  ImGuiIO &io = ImGui::GetIO();
  ImGuiStyle &style = ImGui::GetStyle();

  io.IniFilename = nullptr;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;

  ImFontConfig fontCfg;
  fontCfg.FontDataOwnedByAtlas = false;

  Fonts::JetBrains8 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 12, &fontCfg);
  Fonts::JetBrains10 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 14, &fontCfg);
  Fonts::JetBrains12 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 16, &fontCfg);
  Fonts::JetBrains14 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 18, &fontCfg);
  Fonts::JetBrains16 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 20, &fontCfg);

  io.Fonts->Build();
  io.FontDefault = Fonts::JetBrains14;

  style.WindowPadding = ImVec2(10.f, 10.f);
  style.WindowBorderSize = 0.f;

  ApplyStyleSettings();
}

void Sponge::Gui::ApplyStyleSettings()
{
  ImGuiStyle &style = ImGui::GetStyle();
  ImVec4 *colors = style.Colors;

  style.WindowRounding = Settings::Style::WindowRounding;
  style.ChildRounding = Settings::Style::WindowRounding;
  style.FrameRounding = Settings::Style::HudRounding;
  style.GrabRounding = Settings::Style::HudRounding;

  colors[ImGuiCol_WindowBg] = Gui::FloatToImVec4(Settings::Style::BackgroundColor);

  colors[ImGuiCol_Text] = Gui::FloatToImVec4(Settings::Style::TextColor);
  
  colors[ImGuiCol_FrameBg] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_FrameBgActive] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_FrameBgHovered] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_Button] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_ButtonHovered] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_Header] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  colors[ImGuiCol_HeaderActive] = Gui::FloatToImVec4(Settings::Style::AccentColor);
  
  colors[ImGuiCol_CheckMark] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
  colors[ImGuiCol_SliderGrab] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
  colors[ImGuiCol_SliderGrabActive] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
  colors[ImGuiCol_ButtonActive] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
  colors[ImGuiCol_HeaderHovered] = Gui::FloatToImVec4(Settings::Style::AccentColor2);
}
