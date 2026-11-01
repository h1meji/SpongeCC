#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockPistonExtension : public Block
{
public:
  BlockPistonExtension() : Block() {}
  BlockPistonExtension(jobject instance) : Block(instance) {}
};