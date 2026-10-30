#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Minimal class-file rewriter used by the Java hook library.
// It only touches the Code attribute of the methods being hooked and appends constant pool entries;
// everything else in the class is copied byte for byte.
namespace Sponge::JavaHook::Bytecode
{
  // Native bridge class every hook prologue calls into (defined in the bootstrap class loader)
  inline constexpr const char *BRIDGE_CLASS = "sponge/JavaHookBridge";

  // Hook ids are pushed with sipush, so they have to fit in a signed 16-bit value
  inline constexpr int MAX_HOOK_ID = 32767;

  struct MethodPatch
  {
    std::string name;
    std::string desc;
    int hookId;
  };

  // "(IJLfoo/Bar;[I)Z" -> params {"I", "J", "Lfoo/Bar;", "[I"}, ret "Z"
  bool ParseDescriptor(const std::string &desc, std::vector<std::string> &params, std::string &ret);

  // Inserts a hook prologue at the start of every method in `patches`.
  // The prologue boxes the arguments, calls BRIDGE_CLASS.enter() and either returns the value the bridge
  // hands back (cancelled) or falls through into the untouched original code.
  bool PatchClass(const uint8_t *data, size_t length, const std::vector<MethodPatch> &patches,
                  std::vector<uint8_t> &out, std::string &error);

  // Class file for BRIDGE_CLASS: only static native methods, implemented by javaHook.cpp
  std::vector<uint8_t> BuildBridgeClass();
}
