#pragma once

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/EntityLivingBase.h"

class EntityPlayer : public EntityLivingBase
{
public:
  EntityPlayer() : EntityLivingBase() {}
  EntityPlayer(jobject instance) : EntityLivingBase(instance) {}
};