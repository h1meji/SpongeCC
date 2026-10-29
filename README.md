# SpongeCC

SpongeCC is a injectble C++ client for Minecraft.

This repository includes multiple "projects", each with its own purpose:

- **base/**: Is a base client that can be used to create other clients.
- **client/**: Is the main client that can be used in Minecraft.
- **injector/**: Is the injector that can be used to inject the main client into Minecraft.

## base/

The base project is a C++ client that can be used to create other clients. It includes the following features:

- [x] ImGui menu and overlay rendering.
- [x] JNI integration for Java interaction.
- [ ] ~Hooking of Minecraft methods.~
- [x] Module system.
- [x] Config system.
- [x] Notification system.
- [ ] Linux & Window support.

Modules:

- [x] (Left) Auto Clicker
- [x] No Right Click Delay
- [x] Player ESP

---

**Known Issues** _(can’t reliably reproduce these yet, so no solid fix for now)_:

- Random crashes can occur when detaching the client.
- Sometimes the `MovingObjectPosition$MovingObjectType` fields can’t be found, usually fixed by reinjecting.
- UPS can be low when injecting in the main menu, and then joining a world/serer. Usually fixed by reinjecting, a warning is implemented so you will not miss it.

## client/

The main client that can be used in Minecraft. This is a fully build client with extensive features, like:

- [ ] Friends system
- [x] Custom menu and hud style
- [x] More module settings
- [ ] Multi-threading

Modules:

**Combat**:
- [x] Left Auto Clicker
- [x] Right Auto Clicker
- [x] Aim Assist
- [ ] Reach
- [ ] Velocity
- [ ] Sprint Reset
- [ ] Auto Weapon
- [ ] Auto Soup / Pot

**Visual**:
- [x] Player ESP
- [ ] Tracers
- [ ] Nametags
- [ ] Radar
- [ ] Fullbright
- [ ] Block ESP

**Movement**:
- [ ] Sprint
- [ ] Bridge Assist

**Utility**:
- [ ] Chest Stealer
- [x] No Right Click Delay

**HUD**:
- [x] Info Dock (fps, tps, ping, ect.)
- [ ] Array List

**Settings**:
- [ ] Weapons (select weapon types)

## injector/

The main injector for the client, and can also be used for other .ddl's/.so's. It includes the following features:

- [ ] Custom menu style
- [ ] Custom dll/so path
- [ ] Auto-inject
- [ ] Java process selector
- [ ] Auto-updater
- [ ] Manual PID injection
- [ ] Status indicator
- [ ] Hotkey injection
- [ ] CLI mode