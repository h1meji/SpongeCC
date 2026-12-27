#pragma once

#include <vector>

#include <jni/jni.h>

#include "java/java.h"
#include "sdk/net/minecraft/entity/player/EntityPlayer.h"
#include "sdk/java/util/List.h"

class World
{
public:
  World() {}
  World(jobject instance) : m_instance(instance)
  {
  }

  ~World()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::vector<EntityPlayer> GetPlayerEntities()
  {
    if (this->GetInstance() == nullptr)
      return std::vector<EntityPlayer>();

    static Sponge::Java::LazyField playerEntitiesId{"World", "playerEntities"};
    jobject playerEntities = Sponge::Java::mapper->GetField<jobject>(playerEntitiesId, this->GetInstance());
    List list = List(playerEntities);
    std::vector<EntityPlayer> players = list.ToVector<EntityPlayer>();

    return players;
  }

  long GetTotalWorldTime()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    static Sponge::Java::LazyMethod getTotalWorldTimeM{"World", "getTotalWorldTime"};
    return Sponge::Java::mapper->CallMethod<long>(getTotalWorldTimeM, this->GetInstance());
  }

protected:
  jobject m_instance = nullptr;
};