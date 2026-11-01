#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockDirectional : public Block
{
public:
  BlockDirectional() : Block() {}
  BlockDirectional(jobject instance) : Block(instance) {}
};