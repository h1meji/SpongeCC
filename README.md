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

Modules:
- [x] (Left) Auto Clicker
- [x] No Right Click Delay
- [ ] Player ESP