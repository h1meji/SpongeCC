#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockBush : public Block
{
public:
  BlockBush() : Block() {}
  BlockBush(jobject instance) : Block(instance) {}
};