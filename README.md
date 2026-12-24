<!-- Banner: replace with .github/assets/banner.png (1280×320) -->
<p align="center">
  <img src="https://placehold.co/1280x320/1e1e2e/f9e2af?text=SpongeCC+Banner+1280x320&font=montserrat" alt="SpongeCC banner" width="100%">
</p>

<p align="center">
  <!-- Logo: replace with .github/assets/logo.png (256×256, transparent background) -->
  <img src="https://placehold.co/256x256/1e1e2e/f9e2af?text=Logo%5Cn256x256&font=montserrat" alt="SpongeCC logo" width="112">
</p>

<h1 align="center">SpongeCC</h1>

<p align="center">
  <b>An injectable C++ client for Minecraft 1.8.9</b><br>
  ImGui menus · JNI/JVMTI game access · Java method hooks · module &amp; config system
</p>

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-20-00599C?style=for-the-badge&logo=cplusplus&logoColor=white" alt="C++20">
  <img src="https://img.shields.io/badge/Minecraft-1.8.9-62B47A?style=for-the-badge&logo=minecraft&logoColor=white" alt="Minecraft 1.8.9">
  <img src="https://img.shields.io/badge/Platform-Windows-0078D6?style=for-the-badge&logo=windows&logoColor=white" alt="Windows">
  <img src="https://img.shields.io/badge/Build-CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white" alt="CMake">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPL--3.0-blue?style=for-the-badge" alt="GPL-3.0"></a>
</p>

<p align="center">
  <a href="#-features">Features</a> •
  <a href="#-projects">Projects</a> •
  <a href="#%EF%B8%8F-building">Building</a> •
  <a href="#-usage">Usage</a> •
  <a href="#-java-hooks">Java Hooks</a> •
  <a href="#%EF%B8%8F-roadmap">Roadmap</a> <!-- •
  <a href="#%EF%B8%8F-known-issues">Known Issues</a> -->
</p>

---

## 📸 Showcase

<!-- Screenshots: replace with .github/assets/screenshot-*.png (1920×1080 each, 16:9) -->
<table>
  <tr>
    <td width="50%"><img src="https://placehold.co/1920x1080/1e1e2e/cdd6f4?text=Menu+Screenshot%5Cn1920x1080&font=montserrat" alt="Menu"></td>
    <td width="50%"><img src="https://placehold.co/1920x1080/1e1e2e/cdd6f4?text=ESP+%2F+HUD+Screenshot%5Cn1920x1080&font=montserrat" alt="ESP and HUD"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>Click GUI</b> — modules, settings and configs</sub></td>
    <td align="center"><sub><b>Visuals</b> — player &amp; skeleton ESP, info dock</sub></td>
  </tr>
  <tr>
    <td width="50%"><img src="https://placehold.co/1920x1080/1e1e2e/cdd6f4?text=Java+Hook+Tester%5Cn1920x1080&font=montserrat" alt="Java Hook Tester"></td>
    <td width="50%"><img src="https://placehold.co/1920x1080/1e1e2e/cdd6f4?text=Notifications+Screenshot%5Cn1920x1080&font=montserrat" alt="Notifications"></td>
  </tr>
  <tr>
    <td align="center"><sub><b>Java Hook Tester</b> — hook any method live</sub></td>
    <td align="center"><sub><b>Notifications</b> — toasts for configs and warnings</sub></td>
  </tr>
</table>

---

## ✨ Features

| | Feature | Description |
|:-:|---|---|
| 🎨 | **ImGui overlay** | Menu, HUD and overlay drawn on a hooked `wglSwapBuffers`, in a separate GL context |
| ☕ | **JNI / JVMTI bridge** | Finds the running JVM and Minecraft's class loader, with no Java agent needed |
| 🗺️ | **Mappings** | Vanilla, Forge and Lunar 1.8.9 names resolved from JSON mappings at runtime |
| 🪝 | **Java method hooks** | Observe, cancel or rewrite any Java method: arguments and return values included |
| 🧩 | **Module system** | Self-contained modules with their own settings, menu tab and update loop |
| 💾 | **Configs** | Save and load module settings as JSON in `Documents/SpongeCC/config` |
| 🔔 | **Notifications** | Toast notifications for config actions and runtime warnings |
| 🔌 | **Detach anytime** | Removes its hooks and unloads from the game with a single key |

---

## 📦 Projects

This repository contains several projects, each with its own purpose:

<table>
  <tr>
    <td align="center" width="33%">
      <!-- Icon: replace with .github/assets/icon-base.png (128×128, transparent) -->
      <img src="https://placehold.co/128x128/1e1e2e/a6e3a1?text=base&font=montserrat" width="64" alt="base icon"><br>
      <b><a href="base/">base/</a></b><br>
      <sub>A minimal client template to build other clients on</sub>
    </td>
    <td align="center" width="33%">
      <!-- Icon: replace with .github/assets/icon-client.png (128×128, transparent) -->
      <img src="https://placehold.co/128x128/1e1e2e/f9e2af?text=client&font=montserrat" width="64" alt="client icon"><br>
      <b><a href="client/">client/</a></b><br>
      <sub>The full-featured client for use in Minecraft</sub>
    </td>
    <td align="center" width="33%">
      <!-- Icon: replace with .github/assets/icon-injector.png (128×128, transparent) -->
      <img src="https://placehold.co/128x128/1e1e2e/89b4fa?text=injector&font=montserrat" width="64" alt="injector icon"><br>
      <b>injector/</b><br>
      <sub>Injector for the client or any other DLL <i>(planned)</i></sub>
    </td>
  </tr>
</table>

```
SpongeCC/
├── base/        # Client template: GUI, JNI, hooks, modules, configs
├── client/      # Full client built on the same foundation
├── mappings/    # Vanilla / Forge / Lunar 1.8.9 mappings + tools
└── LICENSE
```

---

## 🛠️ Building

### Requirements

| Requirement | Notes |
|---|---|
| **Windows 10/11 x64** | The only platform supported so far |
| **CMake 3.21+** | |
| **A C++20 compiler** | MinGW-w64 GCC 13+ (e.g. from [Strawberry Perl](https://strawberryperl.com/) or [MSYS2](https://www.msys2.org/)), **or** MSVC (Visual Studio 2022+) |
| **Ninja** | Only needed for the GCC build |
| **Internet access** | For the first configure, which downloads the dependencies |

### With GCC (MinGW) + Ninja

```bash
cd client            # or: cd base
mkdir build && cd build
cmake .. -G Ninja
cmake --build .
```

> [!TIP]
> Set the environment variable `CMAKE_GENERATOR=Ninja` once and a plain `cmake ..` will use Ninja from then on.

The first configure downloads every third-party dependency into the build directory: [MinHook](https://github.com/TsudaKageyu/minhook), [Dear ImGui](https://github.com/ocornut/imgui), [nlohmann/json](https://github.com/nlohmann/json), [stb_image](https://github.com/nothings/stb) and the JNI headers from an [Eclipse Temurin 8](https://adoptium.net/) JDK (~100 MB, once per build directory; pass `-DSPONGE_JDK_DIR=<path to a JDK>` to use a local one instead). Every download is pinned to a version and SHA256 at the top of `CMakeLists.txt`; to update one, change its version and hash there. Both builds link the C++ runtime statically, so the DLL has no extra runtime dependencies.

### With MSVC

Open a *Developer Command Prompt for VS* and run:

```bash
cd client
mkdir build && cd build
cmake ..
cmake --build . --config Release
```

The output DLL is written to `build/bin/`.

---

## 🚀 Usage

1. Launch Minecraft **1.8.9** (Vanilla, Forge or Lunar).
2. Inject `SpongeCC.dll` (or `SpongeCC_Base.dll`) into the game's `javaw.exe` with any DLL injector.
3. Wait for the console to report that SpongeCC finished initializing.

| Key | Action |
|:-:|---|
| <kbd>Insert</kbd> | Open / close the menu |
| <kbd>End</kbd> | Detach the client and unload the DLL |

Logs are written to `Documents/SpongeCC/logs` (debug builds also open a console window).

---

## 🪝 Java Hooks

SpongeCC contains a library for hooking Java methods from C++. Hooked methods are rewritten through JVMTI class retransformation and run your callback on the calling thread before the original code, on any Java version from 8 onward.

```cpp
using namespace Sponge::JavaHook;

// Minecraft.getDebugFPS(): run the original, then double what it returns
int handle = Hook("ave", "ai", "()I", [](CallContext &ctx) {
    int fps = ctx.CallOriginal<int>();
    ctx.SetReturn(fps * 2);
});

Unhook(handle);
```

| Inside a callback | |
|---|---|
| `ctx.Arg<T>(i)` / `ctx.SetArg(i, value)` | Read or replace an argument |
| `ctx.Cancel()` | Skip the original method |
| `ctx.SetReturn(value)` | Skip the original and return `value` |
| `ctx.CallOriginal<T>()` | Run the original with the current arguments |
| `ctx.self` / `ctx.env` | The instance (`nullptr` for static methods) and the thread's `JNIEnv` |

The **Java Hook Tester** window in the base project (opened with the menu) lets you try all of this on any method without writing code.

---

## 🗺️ Roadmap

<details open>
<summary><b>base/</b></summary>

<br>

| Feature | Status |
|---|:-:|
| ImGui menu and overlay rendering | ✅ |
| JNI integration for Java interaction | ✅ |
| Hooking of Minecraft methods | ✅ |
| Java method hooks + tester window | ✅ |
| Module system | ✅ |
| Config system | ✅ |
| Notification system | ✅ |

**Modules:** ✅ Left Auto Clicker · ✅ No Right Click Delay · ✅ Player ESP

</details>

<details open>
<summary><b>client/</b></summary>

<br>

| Feature | Status |
|---|:-:|
| Custom menu and HUD style | ✅ |
| More module settings | ✅ |
| Friends system | 🚧 |

| Category | Modules |
|---|---|
| ⚔️ **Combat** | ✅ Left Auto Clicker · ✅ Right Auto Clicker · ✅ Aim Assist · ✅ Reach · 🚧 Velocity · 🚧 Sprint Reset · 🚧 Auto Weapon · 🚧 Auto Soup / Pot |
| 👁️ **Visual** | ✅ Player ESP · 🚧 Tracers · ✅ Nametags · 🚧 Radar · 🚧 Fullbright · 🚧 Block ESP |
| 🏃 **Movement** | ✅ Sprint · 🚧 Bridge Assist |
| 🧰 **Utility** | ✅ No Right Click Delay · 🚧 Chest Stealer |
| 📊 **HUD** | ✅ Info Dock (FPS, TPS, ping, etc.) · 🚧 Array List |
| ⚙️ **Settings** | ✅ Weapons (select weapon types) |

</details>

<details>
<summary><b>injector/</b></summary>

<br>

The injector for the client, which will also work for other `.dll` files.

| Feature | Status |
|---|:-:|
| Custom menu style | 🚧 |
| Custom DLL/SO path | 🚧 |
| Auto-inject | 🚧 |
| Java process selector | 🚧 |
| Auto-updater | 🚧 |
| Manual PID injection | 🚧 |
| Status indicator | 🚧 |
| Hotkey injection | 🚧 |
| CLI mode | 🚧 |

</details>

<sub>✅ done · 🚧 planned / in progress</sub>

<!--
---

## ⚠️ Known Issues

> [!WARNING]
> These can't be reliably reproduced yet, so there's no solid fix for now.

- 

--->

---

## 📜 License

SpongeCC is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE) for details.

> [!CAUTION]
> This project is for educational purposes. Using modified clients on multiplayer servers may break their rules and get you banned. Use it at your own risk.

<!-- Footer: replace with .github/assets/footer.png (1280×80) -->
<p align="center">
  <img src="https://placehold.co/1280x80/1e1e2e/6c7086?text=Footer+1280x80&font=montserrat" alt="" width="100%">
</p>
