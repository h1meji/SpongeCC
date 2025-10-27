#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/player/AbstractClientPlayer.h"

class EntityPlayerSP : public AbstractClientPlayer
{
public:
  EntityPlayerSP() : AbstractClientPlayer() {}
  EntityPlayerSP(jobject instance) : AbstractClientPlayer(instance) {}
};