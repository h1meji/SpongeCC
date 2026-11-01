#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockMycelium : public Block
{
public:
  BlockMycelium() : Block() {}
  BlockMycelium(jobject instance) : Block(instance) {}
};