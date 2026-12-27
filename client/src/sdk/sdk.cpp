#include "sdk.h"
#include "pch.h"

#include "sdk/net/minecraft/init/Blocks.h"
#include "sdk/net/minecraft/init/Items.h"

bool Sponge::SDK::Initialize()
{
  minecraft = std::make_unique<Minecraft>();
  activeRenderInfo = std::make_unique<ActiveRenderInfo>();

  // Initialize stuff
  Blocks();
  Items();

  return true;
}

void Sponge::SDK::Shutdown()
{
  // The global refs the SDK holds are released by Java::Shutdown (see Java::KeepRef)
  activeRenderInfo.reset();
  minecraft.reset();
}