#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockRedstoneWire : public Block
{
public:
  BlockRedstoneWire() : Block() {}
  BlockRedstoneWire(jobject instance) : Block(instance) {}
};