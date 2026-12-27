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
    static Sponge::Java::LazyMethod setKeyBindStateM{"KeyBinding", "setKeyBindState"};
    Sponge::Java::mapper->CallMethod<void>(setKeyBindStateM, nullptr, (jint)keyCode, (jboolean)pressed);
  }

  void SetPressed(bool pressed)
  {
    if (this->GetInstance() == nullptr)
      return;

    static Sponge::Java::LazyField pressedF{"KeyBinding", "pressed"};
    Sponge::Java::mapper->SetField<bool>(pressedF, pressed, this->GetInstance());
  }

private:
  jobject m_instance = nullptr;
};