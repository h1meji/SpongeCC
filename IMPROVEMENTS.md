# SpongeCC: Improvement Checklist

> Results of a full read of `client/src` (with `base/src` compared against it), the CMake files and the mapping scripts.
> Vendor code (imgui, nlohmann, jni, minhook) was not reviewed.
>
> Paths are relative to `client/src/` unless stated otherwise. Line numbers are from commit `db9b4be`.

<br>

## Legend

| Tag | Meaning |
|:-:|---|
| 🔴 **CRASH** | Can take the game down |
| 🟠 **BUG** | Wrong behaviour |
| 🟣 **LEAK** | Memory, handle or JNI ref leak |
| 🔵 **PERF** | Performance |
| ⚪ **CONSIST** | Consistency / maintainability |
| 🟢 **NICE** | Nice to have |

Each item has the same layout:

- **Where:** the file and line(s)
- **Problem:** what goes wrong
- **Fix:** a suggested way to solve it

<br>

## Contents

1. [Crashes and undefined behaviour](#1-crashes-and-undefined-behaviour)
2. [Threading](#2-threading)
3. [Detach and lifecycle](#3-detach-and-lifecycle)
4. [Memory and resource leaks](#4-memory-and-resource-leaks)
5. [Performance](#5-performance)
6. [Functional bugs](#6-functional-bugs)
7. [Config system](#7-config-system)
8. [Consistency and code structure](#8-consistency-and-code-structure)
9. [Build and tooling](#9-build-and-tooling)
10. [`base/` project](#10-base-project)
11. [README "Known Issues": likely causes](#11-readme-known-issues-likely-causes)

<br>

---

## 1. Crashes and undefined behaviour

### 1.1 Threads and shutdown

- [x] 🔴 **JNI used from the wrong thread when the menu toggles a module or loads a config**
  - **Where:** `gui/renderMenu.cpp:574` (`module->Toggle()`), `:281` (`Config::LoadConfig`), `:495` (`ResetToDefaults`)
  - **Problem:** These run on the render thread inside `wglSwapBuffers`. There `Java::threadEnv` is null, so
    `Java::Env()` returns the **module thread's** `JNIEnv`. `Sprint::SetEnabled/Toggle` (`modules/movement/sprint.h:28-38`)
    then call into Java with another thread's env, and `LoadSettingsFromJson` calls `SetEnabled` too
    (`config/config.cpp:484-489`). A `JNIEnv` is only valid on its own thread.
  - **Fix:** Queue menu actions (toggle, load, reset) and run them at the start of the next `MainLoop` iteration. Or make
    `Env()` look up the env with `vm->GetEnv` when no thread env is set, and never fall back to `Java::env` silently.

- [ ] 🔴 **Detaching unloads the DLL while the render thread may still be running its code**
  - **Where:** `sponge.cpp:43-56`, `gui/renderMenu.cpp:165`
  - **Problem:** `Sponge::Shutdown` runs on the module thread. It calls `MH_DisableHook` and then
    `FreeLibraryAndExitThread`, but the render thread can be inside `hooked_wglSwapBuffers` or `hooked_wndProc` at that
    moment. The Detach button sets `isRunning = false` from **inside** the hook, so this case is very likely.
    This is probably the "random crashes when detaching" item in the README.
  - **Fix:** Add an in-hook counter (atomic increment on entry, decrement on exit) to both hooks. On shutdown, restore
    the wndproc and disable the hooks first, wait until the counter is 0, then wait a few more ms before
    `FreeLibraryAndExitThread`.

- [ ] 🔴 **ImGui/GL teardown runs on the wrong thread and skips steps**
  - **Where:** `gui/gui.cpp:73-86` (`Gui::UninstallHooks`)
  - **Problem:** It calls `wglMakeCurrent(deviceContext, originalGLContext)` on the module thread while that context is
    current on the game thread (this fails). It never calls `ImGui_ImplOpenGL2_Shutdown`, `ImGui_ImplWin32_Shutdown`
    or `ImGui::DestroyContext`.
  - **Fix:** Let the render thread do the teardown in its last hooked frame (set a "shutting down" flag, have the hook
    clean up and signal back), then unhook.

- [ ] 🔴 **Hooks stay installed if `Gui::initialized` is still false**
  - **Where:** `gui/gui.cpp:26`
  - **Problem:** `Gui::Shutdown` returns early when `!initialized`, but `initialized` only becomes true on the first
    hooked frame. If init fails after `Gui::Initialize` (for example in `Modules::Initialize`), or End is pressed before a
    frame is drawn, the MinHook hook still points into the freed DLL.
  - **Fix:** Track "hooks installed" separately from "ImGui initialized".

### 1.2 Data races that can crash

- [ ] 🔴 **Data race on `Notification::toasts`**
  - **Where:** `notification/notification.cpp:25`, callers in `sponge.cpp:90` and the Reach, Spinner and Commands installers
  - **Problem:** `AddNotification` is called from the module thread while `Notification::Render` erases from the same
    vector on the render thread.
  - **Fix:** Guard it with a mutex, or have producers push to a locked queue that `Render` drains.

- [ ] 🔴 **Render thread reads `ClientCache::players` while the module thread replaces it**
  - **Where:** `modules/visual/playerEsp.h:36-42`, `modules/visual/nametags.h:39-45`, `sdk/clientCache.h:250`
  - **Problem:** The fallback path iterates `ClientCache::players` (a vector of `EntityCache`, which holds a
    `std::string`), while `UpdateTick` does `players = std::move(tempPlayers)`. That is a use-after-free.
  - **Fix:** Publish the fallback data through `FrameData` under its mutex, or drop the fallback.

- [ ] 🔴 **Data race in the DebugHUD graphs**
  - **Where:** `modules/hud/debugHud.h:34-44`, `gui/components.h:34-35`
  - **Problem:** `DebugHUD::Update` (module thread) calls `push_back` on `cpuV`, `upsV`, ... while `RenderHud` →
    `DrawMiniGraph` (render thread) reads and `erase`s the same vectors. A reallocation during `PlotLines` reads
    freed memory.
  - **Fix:** Sample on the render thread, or use a mutex or fixed ring buffers.

- [ ] 🔴 **`Keys::keyStates` is an `unordered_map` written from two threads**
  - **Where:** `util/keys.h:265-300`, `gui/components.h:464`
  - **Problem:** `IsPressed/IsDown` insert into it from the module thread (`UpdateModules`, Reach, AimAssist) and from
    the render thread (`KeybindButton`). Concurrent inserts can corrupt the map.
  - **Fix:** Use a fixed `std::array<std::atomic<bool>, 256>` per thread/consumer, or poll keys in one place.

### 1.3 SDK and JNI

- [ ] 🔴 **Uninitialized `m_instance` in SDK default constructors**
  - **Where:** `InventoryPlayer`, `Session`, `Timer`, `GameSettings`, `KeyBinding`, `NetworkPlayerInfo`, `RenderManager`
    (find them with `grep -rn "jobject m_instance;" sdk`)
  - **Problem:** `jobject m_instance;` has no initializer. When the default constructor runs (for example
    `return InventoryPlayer();` in `EntityPlayer.h:18`), `GetInstance() != nullptr` is true on garbage and the next JNI
    call crashes.
  - **Fix:** `= nullptr` everywhere. Better, give all wrappers one shared base class (see [section 8](#8-consistency-and-code-structure)).

- [ ] 🔴 **`RenderManager` owns a global ref but has no copy or move rules**
  - **Where:** `sdk/net/minecraft/client/renderer/entity/RenderManager.h:12-28`
  - **Problem:** It creates a global ref and deletes it in the destructor, but copying the object (implicit copy
    constructor) deletes the same ref twice. The constructor also deletes the caller's local ref.
  - **Fix:** Delete the copy constructor and copy assignment and implement move, or stop owning refs in wrappers and
    rely on the local frame.

- [ ] 🔴 **JNI calls are made while a Java exception is pending**
  - **Where:** `java/mapper/JNIMapper.h:248-324` (`CallMethod`), `sdk/java/util/List.h:38`
  - **Problem:** `CallMethod` never checks `ExceptionCheck`. Any Java exception stays pending, for example a
    `ConcurrentModificationException` from `World.playerEntities.toArray()` called off the game thread, or an NPE in a getter.
    Every JNI call after that is undefined behaviour. `List::ToVector` then calls `GetArrayLength` on a null array.
  - **Fix:** After the call in `CallMethod`: `if (env->ExceptionCheck()) { env->ExceptionClear(); return T{}; }`
    (optionally log once per method). Null-check `objectArray` in `List::ToVector`.

- [ ] 🔴 **`Java::CheckVersion` leaves `NoSuchFieldError` pending**
  - **Where:** `java/java.cpp:250-251`
  - **Problem:** On a non-Lunar game, `GetStaticFieldID` for the Lunar names fails and the exception is never cleared.
    The vanilla and Forge checks that follow then run with an exception pending.
  - **Fix:** Call `ExceptionClear()` after each failed lookup, and delete `minecraftClass`, `theMinecraftObj` and the
    string local refs.

- [ ] 🔴 **`vm->DestroyJavaVM()` on an error path**
  - **Where:** `java/java.cpp:77`
  - **Problem:** This tries to shut down the game's own JVM.
  - **Fix:** Remove it and just `return false`.

- [ ] 🔴 **`Java::GetClass` dereferences `tiEnv` without a null check**
  - **Where:** `java/java.cpp:185-190`
  - **Problem:** The check only looks at `classLoader`. When JVMTI is unavailable (logged as a warning at `:89`), the
    next lookup crashes.
  - **Fix:** Also check `tiEnv` before calling `GetLoadedClasses`.

- [ ] 🔴 **`Strings::Split` can return `nullptr`, and `DecodedSig` builds a `std::string` from it**
  - **Where:** `util/strings.h:44-66`, `java/mapper/JNIMapper.cpp:350-356`
  - **Problem:** A malformed mapping entry means `std::string(nullptr)`, which is UB. The `malloc`'d result is also never
    freed (see [section 4](#4-memory-and-resource-leaks)).
  - **Fix:** Parse with `std::string_view::find('|')`.

### 1.4 Modules, GUI and config

- [ ] 🔴 **Integer divide-by-zero in RightClicker**
  - **Where:** `modules/combat/rightClicker.h:32`, slider at `:145`
  - **Problem:** It divides `1000 / m_nextCps`. With Advanced Mode + Spike Multiplier < 1 (the slider allows 0),
    `maxCps` can drop below `minCps`. `std::uniform_int_distribution(min, max)` with `min > max` is UB and can yield 0,
    and integer `/0` raises an SEH exception that kills the game.
  - **Fix:** Clamp `maxCps >= minCps` and `m_nextCps >= 1`, and work in float milliseconds like LeftClicker.

- [ ] 🔴 **`.bind weapons <key>` dereferences a null pointer**
  - **Where:** `modules/settings/weapons.h:119`, `commands/builtins.cpp:132`
  - **Problem:** `Weapons::GetKeyPtr()` returns `nullptr`, and the bind command writes through it.
  - **Fix:** Check for null and print "this module has no keybind".

- [ ] 🔴 **AutoWeapon indexes `inventoryItems[i]` without a size check**
  - **Where:** `modules/combat/autoWeapon.h:35`
  - **Problem:** If the `mainInventory` mapping fails, the vector is empty.
  - **Fix:** `for (int i = 0; i < 9 && i < (int)inventoryItems.size(); i++)`.

- [ ] 🔴 **`KeybindButton` reads past the end of `Keys::keys`**
  - **Where:** `gui/components.h:454, 472, 480`, `gui/renderMenu.cpp:558-561`
  - **Problem:**
    - `std::clamp(keybind, 0, keys_size)` should be `keys_size - 1`.
    - `Keys::keys[keybind]` is unclamped at `:480` and in `renderMenu.cpp`. A config file with `"Key": 999` is enough.
    - `strncpy_s(name, src, 18)` into `char name[18]` triggers the invalid-parameter handler (abort) for long names.
  - **Fix:** Clamp correctly everywhere. `name` is never used, so remove it.

- [ ] 🔴 **Config values are not validated**
  - **Where:** `config/config.cpp:270-492` (`LoadSettingsFromJson`)
  - **Problem:** Any value is accepted:
    - `BoxType` or `TargetPriority` out of range: `ImGui::Combo` indexes `BoxTypeList[3]` / `TargetPriorityList[3]` past the end.
    - `Smoothness = 0`: division by zero in AimAssist (NaN angles written to the player).
    - `MaxGraphSize <= 0`: `DrawMiniGraph` erases from an empty vector.
    - `MinCps > MaxCps`: see RightClicker above.
  - **Fix:** Clamp every value to the range its slider uses (one helper per setting type).

- [ ] 🔴 **Exceptions can escape the module thread**
  - **Where:** `java/java.cpp:276`, `config/config.cpp:31, 45, 59`
  - **Problem:** `nlohmann::json::parse` in `Java::GetMinecraftVersion` and `std::filesystem::create_directories`
    without an `error_code` throw (for example on a read-only or OneDrive-redirected Documents folder). An exception
    leaving `ThreadEntry` calls `std::terminate`, which kills the game.
  - **Fix:** Wrap the body of `ThreadEntry` in `try/catch(...)` that logs and still runs `Shutdown`, and pass
    `std::error_code` to the filesystem calls.

- [ ] 🔴 **Missing virtual destructor on `ModuleBase`**
  - **Where:** `modules/moduleBase.h`
  - **Problem:** Modules are deleted through `std::unique_ptr<ModuleBase>`, which is UB when the base destructor isn't
    virtual. The derived `std::string`, `std::vector` and `std::mt19937` members are never destroyed.
  - **Fix:** Add `virtual ~ModuleBase() = default;`.

- [ ] 🔴 **`GetClientBrand()` is a non-inline function defined in a header**
  - **Where:** `modules/util/clientBrandChanger.h:92`
  - **Problem:** Including the header in a second `.cpp` breaks the link (ODR violation).
  - **Fix:** Mark it `inline`, or move it into the class as a `static` member.

- [ ] 🔴 **Strings passed as `printf` format strings**
  - **Where:** `modules/hud/infoDock.h:146, 166`, `gui/components.h:70`, plus `ImGui::Text(StyleFormat(...).c_str())` calls
  - **Problem:** Runtime text is used as the format string. Any `%` in a name, config name or translated item name is
    read as a format specifier.
  - **Fix:** Use `TextUnformatted`, or `"%s"`. This also lets you drop the `"CPU%%"` workaround.

<br>

---

## 2. Threading

> The project has three threads touching shared state:
>
> | Thread | Runs |
> |---|---|
> | **Module thread** | `MainLoop`, module `Update()` |
> | **Render / game thread** | `wglSwapBuffers`, `wndProc`, the menu |
> | **JavaHook callbacks** | On the game thread, from hooked Java methods |
>
> Most shared globals are plain `bool` / `float` / `std::string`. The items below don't crash as easily as the ones
> in section 1, but they are still races.

- [ ] 🟠 **`ClientCache::username` is rewritten while it's being drawn**
  - **Where:** `modules/hud/infoDock.h:146`
  - **Problem:** The `std::string` is rewritten every tick on the module thread and read by InfoDock on the render thread.
  - **Fix:** Publish a copy under a mutex (or in `FrameData`).

- [ ] 🟠 **Camera matrices have two writers**
  - **Where:** `sdk/frameData.h:275-276`, `sdk/clientCache.h:363-372`
  - **Problem:** `ClientCache::modelView` / `projection` (64-byte structs) are written by both threads and read by
    `WorldToScreen`. Torn reads cause one-frame ESP glitches.
  - **Fix:** Make the render thread the only writer.

- [ ] 🟠 **Shared flags aren't atomic**
  - **Where:** `Gui::menuOpen`, `Sponge::isRunning`, `ClientCache::isInGame/isInGui`, all `Settings::*`
  - **Problem:** Read across threads without `std::atomic`. Mostly harmless on x86, but the compiler may legally cache
    them in a register (`while (isRunning)`).
  - **Fix:** At minimum make `isRunning`, `menuOpen` and `Gui::initialized` atomic.

- [ ] 🟠 **AimAssist feedback state is shared**
  - **Where:** `AimAssist::m_target`, `m_pitchInfluenced`
  - **Problem:** Written on the module thread, read in `RenderHud`.
  - **Fix:** Publish under a lock or as one atomic snapshot.

- [ ] 🟠 **The logger is not thread-safe**
  - **Where:** `util/logger.h:114-132`
  - **Problem:** `Logger::Log` is called from all threads and writes to `std::cout` and an `ofstream` without a lock.
    Lines interleave and the stream state can be corrupted.
  - **Fix:** Add a mutex.

- [ ] ⚪ **Thread ownership isn't documented**
  - **Fix:** Document it in one place, for example a header comment listing which globals belong to which thread. Use a
    small "publish" helper (`mutex + copy`, or double-buffer) instead of ad-hoc globals.

<br>

---

## 3. Detach and lifecycle

- [ ] 🟠 **The module thread is attached as non-daemon**
  - **Where:** `java/java.cpp:50`
  - **Problem:** `AttachCurrentThread` attaches a non-daemon thread. If the game exits by returning from `main`
    (instead of `System.exit`), `DestroyJavaVM` waits for non-daemon threads and the game hangs on close.
  - **Fix:** Use `AttachCurrentThreadAsDaemon`, as `JavaHook::CurrentEnv` already does.

- [ ] 🟠 **`Java::classLoader` is a local ref used across threads**
  - **Where:** `java/java.cpp:411, 454`
  - **Problem:** It's stored as a **local** ref and deleted with `DeleteLocalRef`. Right now it's only used as a gate in
    `GetClass`.
  - **Fix:** Use `NewGlobalRef` / `DeleteGlobalRef`. Either use it (see [section 5](#5-performance)) or remove it.

- [ ] 🟠 **Shutdown order is wrong**
  - **Where:** `sponge.cpp:50-52`
  - **Problem:** `Java::Shutdown` runs before `Gui::Shutdown`, so for a few frames the render thread still runs
    `FrameData::Update` and module renders while the mapper is already torn down.
  - **Fix:** Stop rendering first (the handshake from section 1), then shut down Java.

- [ ] 🟠 **Shutdown runs for subsystems that never started**
  - **Where:** `sponge.cpp:17-56`
  - **Problem:** `Sponge::Shutdown` runs even when `Initialize` failed half-way, and calls `Shutdown` on subsystems that
    never initialized.
  - **Fix:** Track which subsystems are up and shut down only those, in reverse order.

- [ ] 🟠 **`g_activeCalls` is incremented too late**
  - **Where:** `java/hook/javaHook.cpp:216-219`
  - **Problem:** `Native_enter` increments `g_activeCalls` **after** checking `g_enabled`. A call can pass the check,
    `Shutdown` sees 0 active calls and unloads, and then the call runs freed code.
  - **Fix:** Increment first, then check, and decrement on early return.

- [ ] 🟠 **`JavaHook::Shutdown` unloads even if callbacks are still running**
  - **Where:** `java/hook/javaHook.cpp:744-746`
  - **Problem:** It waits at most 2 s for active callbacks and then unloads anyway.
  - **Fix:** If a callback is still running, refuse to free the library (log an error and leak the DLL) rather than crash.

- [ ] 🟠 **End detaches even when the game isn't focused**
  - **Where:** `sponge.cpp:94`
  - **Problem:** `GetAsyncKeyState(VK_END)` is global, so pressing End in **any** window (browser, IDE) detaches the client.
  - **Fix:** Check `GetForegroundWindow() == Gui::windowHandle` first. You probably want the same check for module
    keybinds in `Modules::UpdateModules`.

- [ ] 🟠 **`wndProc` swallows every message while the menu is open**
  - **Where:** `gui/hooks/wndProc.h:34-38`
  - **Problem:** It returns `1` for **all** messages, including `WM_SIZE`, `WM_CLOSE`, `WM_ACTIVATE`, `WM_SETFOCUS` and
    `WM_DISPLAYCHANGE`. Resizing, alt-tab handling and closing the window break while the menu is open.
  - **Fix:** Only swallow input messages (mouse, keyboard, char, wheel).

- [ ] 🟠 **The menu key toggles on auto-repeat**
  - **Where:** `gui/hooks/wndProc.h:19-25`
  - **Problem:** `WM_KEYDOWN` with bit 30 of `lParam` set is a repeat, so holding Insert flickers the menu.
  - **Fix:** Ignore repeats: `if (lParam & (1 << 30)) ...`.

- [ ] 🟠 **`hooked_wglSwapBuffers` has the wrong return type**
  - **Where:** `gui/hooks/wglSwapBuffers.h:20-23`
  - **Problem:** It's declared returning `bool`; the real `wglSwapBuffers` returns `BOOL` (32-bit).
  - **Fix:** Use `BOOL WINAPI` to match the ABI.

- [ ] 🟠 **The wndproc isn't restored when the window handle changes**
  - **Where:** `gui/hooks/wglSwapBuffers.h:64`
  - **Problem:** On a fullscreen toggle, the old wndproc is never restored and `original_wndProc` is overwritten. If the
    same window is ever hooked twice, `original_wndProc` becomes `hooked_wndProc` and you get infinite recursion.
  - **Fix:** Only subclass when `GetWindowLongPtr(GWLP_WNDPROC) != hooked_wndProc`.

<br>

---

## 4. Memory and resource leaks

- [ ] 🟣 **`Strings::Split` leaks its result**
  - **Where:** `util/strings.h:44-66`
  - **Problem:** It `_strdup`s a result that callers never free. `DecodedSig` calls it 3 times per decode, and decodes
    happen for every mapping lookup at startup plus every `GetMethodName/Descriptor` call.
  - **Fix:** Return `std::string`.

- [ ] 🟣 **`Strings::Concat` leaks every intermediate buffer**
  - **Where:** `util/strings.h:9-17` (used 3x in `Logger::Initialize`)
  - **Fix:** Use `std::string`.

- [ ] 🟠 **`Strings::Center` has a buffer-size bug**
  - **Where:** `util/strings.h:27`
  - **Problem:** `strcpy_s(result, sizeof(result), ...)` uses `sizeof(char*)`, which is 8, so any string longer than 7
    characters triggers the invalid-parameter handler.
  - **Fix:** It's unused; delete it.

- [ ] 🟣 **`Items`/`Blocks` global refs are never released**
  - **Where:** `sdk/net/minecraft/init/Items.h:435`, `sdk/sdk.cpp:19`
  - **Problem:** About 180+ global refs are kept, and `SDK::Shutdown` is empty. Every reinjection adds more.
  - **Fix:** Release them, and reset the `SDK::minecraft` / `activeRenderInfo` unique_ptrs.

- [ ] 🟣 **`List` and `FloatBuffer` leak a class ref per inject**
  - **Where:** `sdk/java/util/List.h:16-23`, `sdk/java/nio/FloatBuffer.h:16-33`
  - **Problem:** A static global class ref is created in `call_once` and never freed. After reinjecting, `once_flag`
    is fresh but the old ref is gone with the old DLL. There's also no null check, so `NewGlobalRef(nullptr)` runs if
    the lookup fails.
  - **Fix:** Release the refs on shutdown and null-check the lookup.

- [ ] 🟣 **`SetupClassLoader` leaks local refs**
  - **Where:** `java/java.cpp:335-427`
  - **Problem:** It leaks local refs for every thread's class loader and the `className` string per loop iteration, plus
    the `threadClass/mapClass/...` classes. It runs on a thread that never returns to Java, so these live forever.
  - **Fix:** Wrap it in `PushLocalFrame` / `PopLocalFrame`.

- [ ] 🟣 **JavaHook ids are never reused**
  - **Where:** `java/hook/javaHook.cpp:61`
  - **Problem:** `g_methods` only grows. Repeated hook/unhook (ClientBrandChanger toggling, the base hook tester)
    eventually hits `MAX_HOOK_ID` and hooking fails.
  - **Fix:** Reuse freed slots once no `CallOriginal` can still reference them, or document the limit.

- [ ] 🟣 **ClientBrandChanger can install the hook twice**
  - **Where:** `modules/util/clientBrandChanger.h:89`
  - **Problem:** `SetEnabled(true)` twice (menu + config load) installs a second hook and loses the first handle. `handle`
    is also uninitialized, so the first `Unhook(handle)` passes garbage.
  - **Fix:** Initialize it to 0, unhook only if non-zero, and hook only if 0.

- [ ] 🟣 **The ImGui font atlas texture and context are never destroyed**
  - **Fix:** See the teardown item in [section 1.1](#11-threads-and-shutdown).

<br>

---

## 5. Performance

### 5.1 Biggest wins

- [ ] 🔵 **Stop resolving IDs on every call**
  - **Where:** every SDK getter, for example `sdk/net/minecraft/client/Minecraft.h`, `sdk/net/minecraft/entity/Entity.h`
  - **Problem:** Each getter calls `mapper->GetFieldID("Class", "field")`, which:
    - builds a `std::string` from `const char*` twice,
    - concatenates `className + ":" + fieldName`,
    - locks a `recursive_mutex`,
    - and does a `std::map` lookup.

    `Minecraft::GetInstance()` does this plus a `GetStaticObjectField` on **every** Minecraft method call. One
    `EntityCache(EntityPlayer)` is about 20 of these per player per tick, and `ClientCache::Update` does dozens every 5 ms.
  - **Fix:** Cache IDs in `static` locals or members once resolved (`static CFieldID f = ...; if (!f.fieldId) f = ...`;
    the retry-on-miss logic stays in the mapper). Cache `theMinecraft` as a global ref, refreshed on world change.
    `ClientCache::Internal::MotionFields` already does this; apply the same pattern everywhere.

- [ ] 🔵 **Full loaded-class scan on every class miss**
  - **Where:** `java/java.cpp:185-212`
  - **Problem:** `Java::GetClass` walks **all** loaded classes with `GetLoadedClasses` + `GetClassSignature` (often 10k+
    classes, several ms) for each lookup. At startup that's `O(mappings × loaded classes)`. Any class that isn't loaded
    yet (for example `GuiInventory`, which `IsInInventory` queries every update in game) triggers a full scan every 2 s.
    This is a likely contributor to the "low UPS after injecting in the menu" issue in the README.
  - **Fix**, pick one:
    - Do **one** scan that fills a `signature → jclass` map for all mapped names, instead of one scan per class.
    - Use the found `classLoader` with `Class.forName(name, false, loader)` / `loader.loadClass` for misses.
    - Enable JVMTI `ClassPrepare` events and resolve classes as they load instead of polling.

### 5.2 Per-update work

- [ ] 🔵 **The inventory is rebuilt every 5 ms**
  - **Where:** `sdk/clientCache.h:344-348`
  - **Problem:** `inventoryItems` (36 wrappers + JNI array reads) and `armorItems` are rebuilt every update, although only
    AutoWeapon uses them.
  - **Fix:** Load them lazily, or once per tick.

- [ ] 🔵 **`Weapons::IsWeapon` is called several times per update**
  - **Where:** `modules/settings/weapons.h:122-126`
  - **Problem:** Each call does a JNI `getUnlocalizedName` + string build + up to 64 `strcmp`. It's called by
    LeftClicker, AimAssist, Reach and AutoWeapon each update.
  - **Fix:** Compute `handItemIsWeapon` once per update in `ClientCache`. Use a `std::unordered_set<std::string>` for the
    weapon list.

- [ ] 🔵 **RightClicker creates a new RNG every update**
  - **Where:** `modules/combat/rightClicker.h:35-36`
  - **Problem:** It constructs a `std::random_device` and seeds a fresh `std::mt19937` (2.5 KB state) every 5 ms.
  - **Fix:** Make the generator a member, as LeftClicker does.

- [ ] 🔵 **AimAssist copies the player list twice**
  - **Where:** `modules/combat/aimAssist.h:54, 81`
  - **Problem:** It copies the whole `players` vector (with strings), then copies each element again in the `for` loop.
  - **Fix:** Use `const auto&`.

### 5.3 Per-frame work

- [ ] 🔵 **ESP and Nametags allocate per player per frame**
  - **Where:** `modules/visual/playerEsp.h:51-72`, `modules/visual/nametags.h:54-75`
  - **Problem:** A `std::vector<Vector3>` of 8 corners per player per frame, plus the bones vector, then each `Data` is
    copied again (`for (Data data : ...)`).
  - **Fix:** Use `std::array<Vector3, 8>` and `const auto&`.

- [ ] 🔵 **The Weapons menu lowercases every item name every frame**
  - **Where:** `modules/settings/weapons.h:94`
  - **Problem:** About 800 string allocations per frame while the tab is open.
  - **Fix:** Store the lowercase forms in `CachedItem`.

- [ ] 🔵🟢 **Strings allocated per widget per frame**
  - **Where:** `StyleFormat`, `"##" + std::string(label)` in `gui/components.h`
  - **Problem:** Fine for now, but it adds up.
  - **Fix:** A small `thread_local char` buffer would remove most per-frame allocations.

### 5.4 Other

- [ ] 🔵 **The logger flushes on every line**
  - **Where:** `util/logger.h:125`
  - **Problem:** It flushes on every line, and flushes **before** writing.
  - **Fix:** Flush on warnings/errors only, or periodically.

- [ ] 🔵 **Mapping lookups go through json every time**
  - **Where:** `java/mapper/JNIMapper.cpp`, `java/java.h:33`
  - **Problem:** `JNIMapper` uses `nlohmann::json::operator[]` chains (`mappings[className]["fields"][fieldName]`) with
    several lookups per access, and `CheckVersion` takes the json **by value**.
  - **Fix:** Pass by `const&`, and convert the mappings into plain structs once at startup.

- [ ] 🔵 **`IsTypeOfBlock` re-reads a static constant**
  - **Where:** `sdk/net/minecraft/util/MovingObjectPosition.h:33-46`
  - **Problem:** It reads the static `BLOCK` enum constant on each call.
  - **Fix:** Cache it as a global ref.

- [ ] 🔵 **`UnhookAll` retransforms once per handle**
  - **Where:** `java/hook/javaHook.cpp:956-967`
  - **Fix:** Group by class and retransform once.

<br>

---

## 6. Functional bugs

### 6.1 Game state

- [ ] 🟠 **`IsInInventory` is true whenever no GUI is open**
  - **Where:** `sdk/net/minecraft/client/Minecraft.h:64` (same bug in `base/`)
  - **Problem:** `JNIEnv::IsInstanceOf(nullptr, clazz)` returns `JNI_TRUE` (a null reference can be cast to any type),
    and `currentScreen` is null in game. Once the inventory class has been loaded:
    - LeftClicker/RightClicker apply the inventory multiplier in normal gameplay.
    - Spinner's `RenderSpinning` always returns early (`modules/util/spinner.h:130`).
  - **Fix:** `jobject screen = ...; return screen && env->IsInstanceOf(screen, cls);`

- [ ] 🟠 **`long` is 32-bit on Windows**
  - **Where:** `java/mapper/JNIMapper.h:149-155, 296-301`, `sdk/net/minecraft/world/World.h:38`, `modules/combat/rightClicker.h:29`
  - **Problem:**
    - `JNIMapper::GetField<long>` / `CallMethod<long>` truncate `jlong`.
    - `World::GetTotalWorldTime` returns `long`.
    - RightClicker stores milliseconds since 1970 in a `long`, which overflows.
    - `char` (8-bit) vs `jchar` (16-bit) and `byte` (unsigned) vs `jbyte` (signed) have the same kind of mismatch.
  - **Fix:** Use `jlong` / `int64_t` and `steady_clock`.

- [ ] 🟠 **TPS goes negative after a world change**
  - **Where:** `sdk/clientCache.h:254-271`
  - **Problem:** `lastTick` is a function `static` that never resets; a new world restarts `totalWorldTime` near 0.
  - **Fix:** Reset it in `ClearPlayers` and clamp `tps >= 0`.

- [ ] 🟠 **Possible wrong class when two class loaders have the same name**
  - **Where:** `java/java.cpp:195-210`
  - **Problem:** `Java::GetClass` returns the **first** loaded class whose signature matches. On Forge/Lunar the same
    name can exist in several loaders, and which one comes first depends on iteration order. This may explain the
    intermittent "`MovingObjectPosition$MovingObjectType` fields can't be found, reinjecting fixes it" issue.
  - **Fix:** Prefer the class whose loader matches Minecraft's loader.

### 6.2 Input

- [ ] 🟠 **`Keys::IsMouseMoving` compares `y` against `x`**
  - **Where:** `util/keys.h:335`: `lastMousePos.y != currentMousePos.x`
  - **Problem:** It almost always returns true, so "Require Mouse Movement" does nothing.
  - **Fix:** Compare `y` with `y`.

- [ ] 🟠 **`IsDown` changes the state that `IsPressed` depends on**
  - **Where:** `util/keys.h:267-290`
  - **Problem:** Calling `IsDown(VK_LBUTTON)` (Reach, AimAssist) eats the edge that `IsPressed(VK_LBUTTON)` needs for a
    module bound to LMB. Two modules on the same key also steal each other's press.
  - **Fix:** Poll keys once per update into `current/previous` arrays and make all queries read-only.

- [ ] 🟠 **The clickers send the wrong coordinates and block the module thread**
  - **Where:** `modules/combat/leftClicker.h:67-69, 160-162`, `modules/combat/rightClicker.h:65-68`
  - **Problem:** `WM_LBUTTONDOWN` is sent with **screen** coordinates from `GetCursorPos`; window messages expect
    **client** coordinates. `SendMessage` also blocks the module thread until the game thread pumps messages.
  - **Fix:** Convert with `ScreenToClient`, and use `PostMessage`, which doesn't block.

### 6.3 Menus and settings

- [ ] 🟠 **The Nametags menu edits the wrong colors**
  - **Where:** `modules/visual/nametags.h:173-174, 177`
  - **Problem:**
    - "Underline Color" and "Friends Color" are bound to `TextColor`, so `LineColor` / `LineColorFriends` can't be changed.
    - "Hit Player Color" is shown based on `PlayerESP::HighlightHitPlayers` instead of `Nametags::HighlightHitPlayers`.
  - **Fix:** Bind each picker to its own setting.

- [ ] 🟠 **Two AimAssist menu bugs**
  - **Where:** `modules/combat/aimAssist.h:294, 316`
  - **Problem:**
    - The "FOV Circle Color" picker is shown when `Feedback` is on instead of `FOVCircle`.
    - The `"%.1f%"` format is invalid.
  - **Fix:** Check `FOVCircle`, and use `"%.1f%%"`.

- [ ] 🟠 **AimAssist math bugs**
  - **Where:** `modules/combat/aimAssist.h:109, 158, 264`
  - **Problem:**
    - `if (w2s.x == NAN)` is always false.
    - `toTarget / toTargetLen` divides by 0 when the target is straight above or below.
    - `abs(float)` may call the `int` overload.
  - **Fix:** Use `std::isnan`, guard the division, and use `fabsf`.

- [ ] 🟠 **Settings are shown in the UI but not implemented**
  - **Where:**
    - AimAssist: `RequireVisibility`, `RequireSprint`, `IgnoreInvisible`, `IgnoreFriends`
    - LeftClicker: `AutoBlock`
    - Nametags/ESP: `isFriend` is always false
  - **Fix:** Hide them, or mark them "coming soon", until they work.

- [ ] 🟠 **The PlayerESP health bar can divide by zero**
  - **Where:** `modules/visual/playerEsp.h:173, 277`
  - **Problem:** It divides by `maxHealth` without a 0-check. Nametags already guards it.
  - **Fix:** Use the same guard as Nametags.

- [ ] 🟠 **Two InfoDock bugs**
  - **Where:** `modules/hud/infoDock.h:19, 97`
  - **Problem:**
    - The early-return check doesn't include `ShowSpeed`.
    - "Speed" uses `pos - lastTickPos` from the module thread, which is noisy.
  - **Fix:** Add `ShowSpeed` to the check; use FrameData or a tick-aligned sample for speed.

- [ ] 🟠 **DebugHUD shows wrong values**
  - **Where:** `util/performance.h:8-15, 51`
  - **Problem:**
    - `GetRamGB` returns `dwMemoryLoad`, which is a **percentage**; the label says "RAM%" while the function name says GB.
    - `GetCpuPercent` multiplies by an extra `* 10.0` and then hides the bad values behind the `< 100` check.
  - **Fix:** Rename `GetRamGB` (or return GB), and remove the `* 10.0`.

- [ ] 🟠 **AutoWeapon is incomplete**
  - **Where:** `modules/combat/autoWeapon.h`
  - **Problem:** It picks the **first** weapon in the hotbar, not the best one. Its `RenderMenu` is empty, so the menu
    shows "This module has no settings". The README also still lists it as 🚧.
  - **Fix:** Pick the best weapon and add settings, or keep it marked as in progress.

- [ ] 🟠 **`ClientBrandChanger::PresetList` is sized wrong**
  - **Where:** `config/settings.h:204`
  - **Problem:** `PresetList[5]` has 4 entries.
  - **Fix:** Use `PresetList[4]`, or let the compiler size it (`PresetList[]`).

### 6.4 GUI details

- [ ] 🟠 **Notification window IDs change when a toast expires**
  - **Where:** `notification/notification.cpp:39`
  - **Problem:** IDs are `"##toast" + index`, so when one expires the others shift IDs and ImGui reuses the wrong window
    sizes. This is part of the flicker the TODO mentions.
  - **Fix:** Give each toast a stable id.

- [ ] 🟠 **Font names don't match their sizes**
  - **Where:** `gui/gui.h:75-78`, `gui/gui.cpp:96-100`
  - **Problem:** `Fonts::JetBrains8..16` are loaded at sizes 12..20, and `CalcTextSize` adds `+4`.
  - **Fix:** Name them by their real size, or drop the offset.

- [ ] 🟠 **Color conversion truncates**
  - **Where:** `DenormalizeRGB` in `gui/gui.h:39`, and `IM_COL32(c * 255, ...)` all over the code
  - **Problem:** `n * 255` is truncated instead of rounded.
  - **Fix:** Use `ImGui::ColorConvertFloat4ToU32(FloatToImVec4(col))` in one helper.

<br>

---

## 7. Config system

- [ ] 🟠 **AutoWeapon's settings are never saved or loaded**
  - **Where:** `config/config.cpp`
  - **Problem:** AutoWeapon is missing from both `LoadSettingsFromJson` and `SaveSettingsToJson`.
  - **Fix:** Add it to both.

- [ ] 🟠 **A config that fails half-way leaves modules in a mixed state**
  - **Where:** `config/config.cpp:270-492`
  - **Problem:** A type mismatch (for example `"Enabled": "yes"`) throws from `value()` in the middle of loading, after some
    settings are already applied. The `SetEnabled` reconciliation loop at the end never runs, so a ClientBrandChanger or
    Sprint state can disagree with its flag.
  - **Fix:** Load into a temporary copy, or catch per section and always run the enabled-state reconciliation.

- [ ] 🟠 **Saving isn't atomic**
  - **Where:** `config/config.cpp:195-203`
  - **Problem:** `SaveConfig` writes the file in place; a crash mid-write corrupts it.
  - **Fix:** Write to `name.config.tmp`, then `std::filesystem::rename`.

- [ ] 🟠 **Paths break for non-ASCII usernames**
  - **Where:** `config/config.cpp:15`
  - **Problem:** `SHGetFolderPathA` (ANSI) fails or garbles paths for Windows usernames with non-ASCII characters.
  - **Fix:** Use `SHGetKnownFolderPath(FOLDERID_Documents)`, and keep paths as `std::filesystem::path` (wide).

- [ ] ⚪ **Every setting is written down 3–4 times**
  - **Problem:** Default in `settings.h`, default again in `value("X", default)`, key in save, key in load, and widget in
    `RenderMenu`. They have already drifted (AutoWeapon is missing; defaults must be kept in sync by hand).
  - **Fix:** Consider a small settings registry, for example:

    ```cpp
    struct Setting { const char* key; std::variant<bool*, int*, float*, float(*)[4]> ptr; float min, max; };
    ```

    Each module declares its list once. Save, load, clamping, reset-to-defaults and (optionally) the menu are generated
    from it. `CaptureDefaults` then becomes trivial.

- [ ] ⚪ **JSON keys don't match the variable names**
  - **Example:** `"AllowInventory"` vs `AllowInInventory`
  - **Problem:** It makes grep and renames harder.

<br>

---

## 8. Consistency and code structure

### 8.1 Modules

- [ ] ⚪ **Module boilerplate is repeated in every module**
  - **Problem:** Every module repeats `GetName/GetDescription/GetCategory/GetKey/GetKeyPtr/IsEnabled/...` and redeclares
    `m_name/m_description/m_category`, while `ModuleBase` declares private versions of the same members that nobody uses.
    `Toggle` and `SetEnabled` also behave differently per module: some call `SetEnabled`, others flip the flag directly
    and skip side effects, and ClientBrandChanger and Sprint duplicate the logic.
  - **Fix:** Move name/description/category/enabled/key into `ModuleBase` (set through the constructor), make `Toggle()`
    non-virtual (`SetEnabled(!IsEnabled())`), and add `OnEnable()` / `OnDisable()` hooks.

- [ ] ⚪ **No `override` keywords**
  - **Fix:** Add `override` to all module methods; it catches signature drift at compile time.

- [ ] ⚪ **All modules are header-only**
  - **Problem:** A change to any module header recompiles everything that includes `modules.h`.
  - **Fix:** Move the bodies to `.cpp` files.

- [ ] ⚪ **LeftClicker and RightClicker duplicate the same timing logic**
  - **Problem:** Implemented twice, in two different styles.
  - **Fix:** Extract a shared `Clicker` base.

- [ ] ⚪ **ESP and Nametags duplicate code**
  - **Problem:** `BuildRenderData`, the bounding-box corner code and `GetScreenBounds` are copied.
  - **Fix:** Move them to a shared helper (for example in `FrameData` or `util/camera`).

### 8.2 SDK and Java layer

- [ ] ⚪ **SDK wrappers have no common base**
  - **Fix:** Give them one base class (`JavaObject { jobject m_instance = nullptr; ... }`) with a shared null check, and a
    macro/helper for the "lookup ID + get field" pattern. That also fixes the uninitialized-pointer bug from section 1 in
    one place. Decide on one ownership rule (local refs only, scoped to the frame) and apply it everywhere;
    `RenderManager` currently differs from all other wrappers.

- [ ] ⚪ **The `String` wrapper returns modified UTF-8**
  - **Problem:** `GetStringUTFChars` returns *modified* UTF-8 (a null char is encoded as 2 bytes, supplementary
    characters as surrogate pairs). Fine for names, but not for chat or translated text. The result is also not
    null-checked.
  - **Fix:** Convert through `GetStringChars` + UTF-16→UTF-8 if you ever show chat or translated text, and check for null.

- [ ] ⚪ **Three copies of "scan all loaded classes for a signature"**
  - **Where:** `Java::GetClass`, `JavaHook::FindLoadedClass`, `EnsureBridgeFor`
  - **Fix:** Make it one helper.

- [ ] ⚪ **Logging inconsistencies in `JNIMapper`**
  - **Where:** `java/mapper/JNIMapper.cpp:20, 46`
  - **Problem:** `LOG_INFO("Loaded %d mappings", mappings.size() - 1)` passes a `size_t` to `%d`, and the constructor's
    `catch` prints to `std::cerr` instead of `LOG_ERROR`.
  - **Fix:** Use `%zu` and `LOG_ERROR`.

### 8.3 Shared utilities

- [ ] ⚪ **Mixed random number sources**
  - **Problem:** `rand()` (Reach, AimAssist), `mt19937` members (LeftClicker), per-call `mt19937` (RightClicker).
  - **Fix:** Use one shared RNG utility.

- [ ] ⚪ **Mixed clocks**
  - **Problem:** `steady_clock`, `system_clock`, `high_resolution_clock`, `GetTickCount64` and `ImGui::GetTime` are all used.
  - **Fix:** Use `steady_clock` everywhere for intervals.

- [ ] ⚪ **`MoveCursorToCenter` calls JNI from the render thread**
  - **Where:** `gui/gui.h:44-65`
  - **Problem:** It calls `SDK::minecraft->IsInGui()` from `wndProc` / the render thread; this is the same wrong-thread env
    problem as in section 1.
  - **Fix:** Use the cached `ClientCache::isInGui`.

### 8.4 Style

- [ ] ⚪ **Typos in identifiers and strings**
  - `UNKOWN` / `"Unkown"`
  - `"could not befound"`
  - `HorizontalSeperator` / `VerticalSeperator`
  - `DegToRadiants` / `RadiantsToDeg`
  - `angels` (EntityCache constructor)
  - `"lcoal player"`
  - `"non-staic"`

- [ ] ⚪ **Mixed indentation**
  - **Problem:** Most files use 2 spaces; `clientBrandChanger.h` uses 4.
  - **Fix:** Add a `.clang-format` and run it once.

- [ ] ⚪ **`pch.h` include order**
  - **Problem:** `#include "x.h"` comes before `#include "pch.h"` in `.cpp` files. With MSVC precompiled headers, the
    PCH must be first. CMake's `target_precompile_headers` force-includes it, so the manual include is redundant anyway.
  - **Fix:** Pick one approach.

- [ ] ⚪ **Notification text style varies**
  - **Problem:** Some notifications are ALL CAPS ("REACH: MISSING MAPPINGS..."), others aren't.
  - **Fix:** Choose one style.

### 8.5 Cleanup

- [ ] 🟢 **Dead code**
  - `stb_image` is compiled with `STB_IMAGE_IMPLEMENTATION` for a commented-out block (`renderMenu.cpp:13-14, 693-724`).
  - `CameraUtils::WorldToScreenS`, `GetCameraPosition`, `Strings::Center`, `Keys::SendKey(INPUT)` and `IsHeld/IsIdle`
    look unused.
  - `imgui_demo.cpp` is compiled into the DLL through the vendor glob.

- [ ] 🟢 **No logging in Release**
  - **Where:** `util/logger.h`
  - **Problem:** The whole `Log` body is inside `#ifndef NDEBUG`, so release users have no log file when something breaks.
  - **Fix:** Keep file logging (at least warnings and errors) in Release and only skip the console.

<br>

---

## 9. Build and tooling

- [ ] ⚪ **The default build type is Debug**
  - **Where:** `client/CMakeLists.txt:8-10`
  - **Problem:** Release users who build with plain `cmake ..` get a console window and an unoptimized DLL.
  - **Fix:** Default to `Release` (or `RelWithDebInfo`).

- [ ] ⚪ **No warning flags**
  - **Problem:** Several bugs above (`%d` vs `size_t`, missing virtual destructor, `abs(float)`, uninitialized members,
    format strings) would have been compiler warnings.
  - **Fix:** Add `-Wall -Wextra` (GCC) / `/W4` (MSVC).

- [ ] ⚪ **The MSVC build links the CRT dynamically**
  - **Problem:** The target needs the VC++ runtime installed, unlike the static GCC build.
  - **Fix:** Set `CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"` to match the "no extra runtime
    dependencies" claim in the README.

- [ ] ⚪ **`rsc.h` is generated into the source tree and tracked in git**
  - **Where:** `src/java/rsc.h`, `mappings/json_to_cpp_hex.py`
  - **Problem:** Every build that touches the mappings dirties the working tree. `json_to_cpp_hex.py` walks with `os.walk`
    (unordered), so the output order can change between machines.
  - **Fix:** Generate it into `${CMAKE_BINARY_DIR}/generated/` and untrack it. Sort the file list in the script.

- [ ] ⚪ **The source glob misses new files**
  - **Problem:** `file(GLOB_RECURSE SOURCE_FILES ...)` without `CONFIGURE_DEPENDS` means new `.cpp` files need a manual
    re-configure.
  - **Fix:** Add `CONFIGURE_DEPENDS`, or list sources explicitly.

- [ ] 🟢 **Check the mappings automatically**
  - **Fix:** Run `mappings/mapping_checker.py` as part of the build or in CI, so a broken mapping is caught before runtime.

- [ ] 🟢 **Add CI**
  - **Fix:** A GitHub Actions workflow that builds `base` and `client` with both MSVC and MinGW.

- [ ] 🟢 **Add unit tests for the parts that don't need a JVM**
  - `Bytecode::PatchClass` / `ParseDescriptor` (`classFile.cpp`, the riskiest code in the project)
  - `Commands::Tokenize` / `Colorize`
  - `Config::IsValidConfigName`
  - `Math::WrapAngleTo180`
  - `DecodedSig`

<br>

---

## 10. `base/` project

- [ ] ⚪ **`base/` and `client/` have drifted apart**
  - **Problem:** `base/src` and `client/src` share about 60 files, but only 12 are identical. Many fixes made in `client`
    never reached `base`: it still has the `DestroyJavaVM` call, the `IsInstanceOf` null bug, the local-ref `classLoader`,
    and so on.
  - **Fix:** Move the shared layers into a `core/` static library that both projects link, so a fix lands once:
    - `java/`, `java/hook/`, `java/mapper/`
    - `sdk/`
    - `gui/hooks/`
    - `util/`, `notification/`
    - the `config` core

- [ ] ⚪ **Until then, port the fixes**
  - Every item in sections 1–4 that touches a shared file applies to `base/` as well.

<br>

---

## 11. README "Known Issues": likely causes

| Known issue | Likely related items |
|---|---|
| Random crashes when detaching | [1.1](#11-threads-and-shutdown) detach race, ImGui/GL teardown on the wrong thread, `Gui::initialized` gate · [3](#3-detach-and-lifecycle) `g_activeCalls` order, shutdown order |
| `MovingObjectType` fields sometimes not found | [6.1](#61-game-state) duplicate class names across class loaders · [1.3](#13-sdk-and-jni) `CheckVersion` leaving an exception pending |
| Low UPS after injecting in the menu | [5.1](#51-biggest-wins) full class scan per miss (retried every 2 s per missing class), per-call ID lookups |
