#pragma once

#include <atomic>

#include <windows.h>
#include <gl/GL.h>

#include <imgui/imgui.h>
#include <imgui/imgui_impl_win32.h>
#include <imgui/imgui_impl_opengl2.h>

#include "gui/hooks/wndProc.h"
#include "sdk/frameData.h"

namespace Sponge::Gui
{
  inline std::atomic_flag clipCursor = ATOMIC_FLAG_INIT;
  inline RECT originalClip = {0, 0, 0, 0};

  typedef bool(__stdcall *template_wglSwapBuffers)(HDC hdc);
  inline template_wglSwapBuffers original_wglSwapBuffers = nullptr;

  bool __stdcall hooked_wglSwapBuffers(_In_ HDC hdc)
  {
    HookGuard guard;

    if (teardownRequested)
    {
      if (!teardownDone)
      {
        TeardownOnRenderThread(hdc);
        teardownDone = true;
      }
      return original_wglSwapBuffers(hdc);
    }

    if (windowHandle != WindowFromDC(hdc) || !initialized) // window handle changes when you enter/exit fullscreen mode
    {
      windowHandle = WindowFromDC(hdc);
      originalGLContext = wglGetCurrentContext();
      wglMakeCurrent(hdc, originalGLContext);

      if (initialized)
      {
        wglMakeCurrent(hdc, menuGLContext);
        ImGui_ImplOpenGL2_Shutdown();
        ImGui_ImplWin32_Shutdown();
        wglMakeCurrent(hdc, originalGLContext);
      }

      if (!initialized)
      {
        menuGLContext = wglCreateContext(hdc);
        wglMakeCurrent(hdc, menuGLContext);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        GLint viewport[4];
        glGetIntegerv(GL_VIEWPORT, viewport);

        glOrtho(0, viewport[2], viewport[3], 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);

        imGuiContext = ImGui::CreateContext();

        SetupImGuiStyle();

        initialized = true;
      }

      ImGui_ImplWin32_Init(windowHandle);
      ImGui_ImplOpenGL2_Init();

      // (re)hook wndProc
      original_wndProc = (template_wndProc)SetWindowLongPtr(windowHandle, GWLP_WNDPROC, (LONG_PTR)hooked_wndProc);

      wglMakeCurrent(hdc, originalGLContext);

      return original_wglSwapBuffers(hdc);
    }

    deviceContext = hdc;
    windowHandle = WindowFromDC(hdc);
    originalGLContext = wglGetCurrentContext();

    wglMakeCurrent(hdc, menuGLContext);

    ImGui_ImplOpenGL2_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    if (menuOpen)
    {
      if (clipCursor.test_and_set())
        GetClipCursor(&originalClip);
      ClipCursor(NULL);

      RenderMenu();
    }
    else if (originalClip.right > originalClip.left && originalClip.bottom > originalClip.top)
    {
      ClipCursor(&originalClip);
      clipCursor.clear();
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("Overlay", nullptr,
                 ImGuiWindowFlags_NoTitleBar |
                     ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoScrollbar |
                     ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoFocusOnAppearing |
                     ImGuiWindowFlags_NoBringToFrontOnFocus |
                     ImGuiWindowFlags_NoBackground);

    // read per-frame game state here, on the game thread, so the overlay matches the frame on screen
    if (ClientCache::isInGame || ClientCache::isInLobby)
      FrameData::Update();

    RenderOverlay();
    RenderHud();

    ImGui::End();
    ImGui::PopStyleVar();

    ImGui::EndFrame();
    ImGui::Render();

    ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());

    wglMakeCurrent(hdc, originalGLContext);
    return original_wglSwapBuffers(hdc);
  }
}