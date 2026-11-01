#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/block/BlockPane.h"

class BlockStainedGlassPane : public BlockPane
{
public:
  BlockStainedGlassPane() : BlockPane() {}
  BlockStainedGlassPane(jobject instance) : BlockPane(instance) {}
};