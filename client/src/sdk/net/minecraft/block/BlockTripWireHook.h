#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockTripWireHook : public Block
{
public:
  BlockTripWireHook() : Block() {}
  BlockTripWireHook(jobject instance) : Block(instance) {}
};