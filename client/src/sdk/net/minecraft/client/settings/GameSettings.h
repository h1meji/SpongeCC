#pragma once

#include <jni/jni.h>

#include "java/java.h"

class GameSettings
{
public:
  GameSettings() {}
  GameSettings(jobject instance) : m_instance(instance)
  {
  }

  ~GameSettings()
  {
  }

  jobject GetInstance() { return m_instance; }

  int GetThirdPersonView()
  {
    if (this->GetInstance() == nullptr)
      return 0;
    
    CFieldID thirdPersonViewF = Sponge::Java::mapper->GetFieldID("GameSettings", "thirdPersonView");
    return Sponge::Java::mapper->GetField<int>(thirdPersonViewF, this->GetInstance());
  }

private:
  jobject m_instance;
};