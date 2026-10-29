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
  ImGuiIO &io = ImGui::GetIO();
  ImGuiStyle &style = ImGui::GetStyle();

  io.IniFilename = nullptr;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;

  Fonts::JetBrains8 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 12);
  Fonts::JetBrains10 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 14);
  Fonts::JetBrains12 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 16);
  Fonts::JetBrains14 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 18);
  Fonts::JetBrains16 = io.Fonts->AddFontFromMemoryTTF(jetbrains_font, sizeof(jetbrains_font), 20);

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
