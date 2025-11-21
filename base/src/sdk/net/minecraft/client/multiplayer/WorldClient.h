#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/world/World.h"

class WorldClient : public World
{
public:
  WorldClient() : World() {}
  WorldClient(jobject instance) : World(instance) {}
};