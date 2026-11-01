#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockContainer : public Block
{
public:
  BlockContainer() : Block() {}
  BlockContainer(jobject instance) : Block(instance) {}
};