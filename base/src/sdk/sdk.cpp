#include "sdk.h"

void Sponge::SDK::Initialize()
{
  minecraft = std::make_unique<Minecraft>();
}

void Sponge::SDK::Shutdown()
{
}