#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockLeavesBase : public Block
{
public:
  BlockLeavesBase() : Block() {}
  BlockLeavesBase(jobject instance) : Block(instance) {}
};