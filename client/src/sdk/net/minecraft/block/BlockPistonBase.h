#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockPistonBase : public Block
{
public:
  BlockPistonBase() : Block() {}
  BlockPistonBase(jobject instance) : Block(instance) {}
};