#pragma once

#include <jni/jni.h>

#include "java/java.h"

#include "sdk/net/minecraft/client/settings/KeyBinding.h"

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

  float GetSensitivity()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    CFieldID mouseSensitivityF = Sponge::Java::mapper->GetFieldID("GameSettings", "mouseSensitivity");
    return Sponge::Java::mapper->GetField<float>(mouseSensitivityF, this->GetInstance());
  }

  float GetFOV()
  {
    if (this->GetInstance() == nullptr)
      return 0;

    CFieldID fovSettingF = Sponge::Java::mapper->GetFieldID("GameSettings", "fovSetting");
    return Sponge::Java::mapper->GetField<float>(fovSettingF, this->GetInstance());
  }

  KeyBinding GetKeyBindSprint()
  {
    if (this->GetInstance() == nullptr)
      return KeyBinding(nullptr);
    
    CFieldID keyBindSprintF = Sponge::Java::mapper->GetFieldID("GameSettings", "keyBindSprint");
    jobject keyBindSprintObj = Sponge::Java::mapper->GetField<jobject>(keyBindSprintF, this->GetInstance());
    return KeyBinding(keyBindSprintObj);
  }

private:
  jobject m_instance = nullptr;
};