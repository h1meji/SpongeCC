#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/util/StatCollector.h"

class Block
{
public:
  Block() {}
  Block(jobject instance) : m_instance(instance)
  {
  }

  ~Block()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::string GetUnlocalizedName()
  {
    if (this->GetInstance() == nullptr)
      return "";

    static Sponge::Java::LazyMethod getUnlocalizedNameM{"Block", "getUnlocalizedName"};
    return String(Sponge::Java::mapper->CallMethod<jobject>(getUnlocalizedNameM, this->GetInstance())).ToString();
  }

  std::string GetLocalizedName()
  {
    if (this->GetInstance() == nullptr)
      return "";
    
    return StatCollector::TranslateToLocal(this->GetUnlocalizedName() + ".name");
  }

private:
  jobject m_instance = nullptr;
};