#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockDirectional.h"

class BlockRedstoneDiode : public BlockDirectional
{
public:
  BlockRedstoneDiode() : BlockDirectional() {}
  BlockRedstoneDiode(jobject instance) : BlockDirectional(instance) {}
};