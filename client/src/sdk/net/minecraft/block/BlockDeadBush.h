#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockBush.h"

class BlockDeadBush : public BlockBush
{
public:
  BlockDeadBush() : BlockBush() {}
  BlockDeadBush(jobject instance) : BlockBush(instance) {}
};