#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockPistonMoving : public BlockContainer
{
public:
  BlockPistonMoving() : BlockContainer() {}
  BlockPistonMoving(jobject instance) : BlockContainer(instance) {}
};