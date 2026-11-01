#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/util/StatCollector.h"

class Item
{
public:
  Item() {}
  Item(jobject instance) : m_instance(instance)
  {
  }

  ~Item()
  {
  }

  jobject GetInstance() { return m_instance; }

  std::string GetUnlocalizedName()
  {
    if (this->GetInstance() == nullptr)
      return "";

    CMethodID getUnlocalizedNameM = Sponge::Java::mapper->GetMethodID("Item", "getUnlocalizedName");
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