#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBush.h"

class BlockDoublePlant : public BlockBush
{
public:
  BlockDoublePlant() : BlockBush() {}
  BlockDoublePlant(jobject instance) : BlockBush(instance) {}
};