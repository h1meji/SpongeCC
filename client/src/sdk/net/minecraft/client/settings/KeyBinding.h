#pragma once

#include <jni/jni.h>

#include "java/java.h"

class KeyBinding
{
public:
  KeyBinding() {}
  KeyBinding(jobject instance) : m_instance(instance)
  {
  }

  ~KeyBinding()
  {
  }

  jobject GetInstance() { return m_instance; }

  static inline void SetKeyBindState(int keyCode, bool pressed)
  {
    CMethodID setKeyBindStateM = Sponge::Java::mapper->GetMethodID("KeyBinding", "setKeyBindState");
    Sponge::Java::mapper->CallMethod<void>(setKeyBindStateM, nullptr, (jint)keyCode, (jboolean)pressed);
  }

  void SetPressed(bool pressed)
  {
    if (this->GetInstance() == nullptr)
      return;

    CFieldID pressedF = Sponge::Java::mapper->GetFieldID("KeyBinding", "pressed");
    Sponge::Java::mapper->SetField<bool>(pressedF, pressed, this->GetInstance());
  }

private:
  jobject m_instance = nullptr;
};