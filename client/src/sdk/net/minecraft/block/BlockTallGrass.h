#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBush.h"

class BlockTallGrass : public BlockBush
{
public:
  BlockTallGrass() : BlockBush() {}
  BlockTallGrass(jobject instance) : BlockBush(instance) {}
};