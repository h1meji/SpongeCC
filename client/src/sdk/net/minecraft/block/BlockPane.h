#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/Block.h"

class BlockPane : public Block
{
public:
  BlockPane() : Block() {}
  BlockPane(jobject instance) : Block(instance) {}
};