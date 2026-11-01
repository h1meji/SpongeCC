#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockLiquid : public Block
{
public:
  BlockLiquid() : Block() {}
  BlockLiquid(jobject instance) : Block(instance) {}
};