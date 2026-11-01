#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockGrass : public Block
{
public:
  BlockGrass() : Block() {}
  BlockGrass(jobject instance) : Block(instance) {}
};