#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockFalling : public Block
{
public:
  BlockFalling() : Block() {}
  BlockFalling(jobject instance) : Block(instance) {}
};