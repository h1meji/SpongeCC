#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockCactus : public Block
{
public:
  BlockCactus() : Block() {}
  BlockCactus(jobject instance) : Block(instance) {}
};