#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockReed : public Block
{
public:
  BlockReed() : Block() {}
  BlockReed(jobject instance) : Block(instance) {}
};