#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockBreakable : public Block
{
public:
  BlockBreakable() : Block() {}
  BlockBreakable(jobject instance) : Block(instance) {}
};