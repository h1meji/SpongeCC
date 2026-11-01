#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockContainer.h"

class BlockChest : public BlockContainer
{
public:
  BlockChest() : BlockContainer() {}
  BlockChest(jobject instance) : BlockContainer(instance) {}
};