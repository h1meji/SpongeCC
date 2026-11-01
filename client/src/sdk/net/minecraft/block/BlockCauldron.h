#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockCauldron : public Block
{
public:
  BlockCauldron() : Block() {}
  BlockCauldron(jobject instance) : Block(instance) {}
};