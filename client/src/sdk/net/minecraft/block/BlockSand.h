#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockFalling.h"

class BlockSand : public BlockFalling
{
public:
  BlockSand() : BlockFalling() {}
  BlockSand(jobject instance) : BlockFalling(instance) {}
};