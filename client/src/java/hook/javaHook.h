#pragma once

#include <functional>
#include <string>
#include <type_traits>
#include <vector>

#include <jni/jni.h>

// Java method hooks.
//
// Hooking a method retransforms its class (JVMTI) so the method starts with a call into native code.
// Every call of the method then runs the registered callbacks on the calling thread, before the original body.
// From a callback you can read/change the arguments, cancel the call, replace the return value,
// or run the original yourself and change what it returned.
//
// Changed arguments only exist on the native side (the prologue hands us boxed copies), so when a callback
// changes an argument without cancelling, the call is cancelled for it and the original is run through JNI
// with the new arguments; the caller gets that result.
//
//   Sponge::JavaHook::Hook("ave", "ai", "()I", [](Sponge::JavaHook::CallContext &ctx)
//   {
//     int fps = ctx.CallOriginal<int>(); // real Minecraft.getDebugFPS()
//     ctx.SetReturn(fps * 2);            // caller sees the doubled value
//   });
//
// Callbacks run on whatever thread calls the method (usually the game thread). While they run,
// Sponge::Java::Env(), the mapper and the SDK wrappers use that thread's env (same as ctx.env), so the SDK
// can be used normally. Never use Sponge::Java::env (the module thread's env) directly inside them.
namespace Sponge::JavaHook
{
  struct HookedMethod;

  class CallContext
  {
  public:
    CallContext(JNIEnv *env, const HookedMethod *method, jobject self, jobjectArray args);

    JNIEnv *const env;
    const jobject self; // nullptr for static methods

    const std::string &ClassName() const;
    const std::string &MethodName() const;
    const std::string &Descriptor() const;

    int ArgCount() const { return static_cast<int>(args.size()); }
    char ArgType(int i) const;  // 'Z' 'B' 'C' 'S' 'I' 'J' 'F' 'D', 'L' for objects, '[' for arrays
    char ReturnType() const;    // same, plus 'V'

    template <typename T>
    T Arg(int i) const { return FromValue<T>(ArgType(i), args.at(i)); }
    jvalue ArgValue(int i) const { return args.at(i); }

    // Changes an argument. CallOriginal() uses the new value, and if the callbacks don't cancel the call,
    // the original method is run with the new arguments and its result is returned to the caller.
    template <typename T>
    void SetArg(int i, T value) { SetArgValue(i, ToValue(ArgType(i), value)); }
    void SetArgValue(int i, jvalue value);
    bool ArgsModified() const { return argsModified; }

    // Skip the original method; it returns 0 / false / null
    void Cancel();

    // Skip the original method and return `value` instead
    template <typename T>
    void SetReturn(T value) { SetReturnValue(ToValue(ReturnType(), value)); }
    void SetReturnValue(jvalue value);

    // Runs the original method with the current arguments, without re-entering the hooks.
    // If it throws, the exception is left pending on env (check env->ExceptionCheck()).
    jvalue CallOriginal();

    template <typename T>
    T CallOriginal() { return FromValue<T>(ReturnType(), CallOriginal()); }

    bool IsCancelled() const { return cancelled; }
    jvalue ReturnValue() const { return result; }

    template <typename T>
    static jvalue ToValue(char type, T value);

    template <typename T>
    static T FromValue(char type, jvalue value);

  private:
    const HookedMethod *method;
    std::vector<jvalue> args;
    bool argsModified = false;
    bool cancelled = false;
    jvalue result{};
  };

  using Callback = std::function<void(CallContext &ctx)>;

  bool Initialize(JavaVM *vm);
  bool Shutdown();
  bool IsInitialized();

  // className is the internal name as the JVM sees it ("net/minecraft/client/Minecraft", or obfuscated "ave").
  // descriptor is the JVM method descriptor, e.g. "(IF)Ljava/lang/String;".
  // Several callbacks can hook the same method; they run in hook order until one cancels.
  // Returns a handle for Unhook(), or 0 on failure with the reason in `error`.
  int Hook(const std::string &className, const std::string &methodName, const std::string &descriptor,
           Callback callback, std::string *error = nullptr);

  bool Unhook(int handle, std::string *error = nullptr);
  void UnhookAll();

  template <typename T>
  jvalue CallContext::ToValue(char type, T value)
  {
    jvalue v{};
    if constexpr (std::is_pointer_v<T> || std::is_null_pointer_v<T>)
    {
      v.l = static_cast<jobject>(value);
    }
    else
    {
      static_assert(std::is_arithmetic_v<T>, "JavaHook values must be numbers, bools or jobjects");
      switch (type)
      {
      case 'Z': v.z = value ? JNI_TRUE : JNI_FALSE; break;
      case 'B': v.b = static_cast<jbyte>(value); break;
      case 'C': v.c = static_cast<jchar>(value); break;
      case 'S': v.s = static_cast<jshort>(value); break;
      case 'I': v.i = static_cast<jint>(value); break;
      case 'J': v.j = static_cast<jlong>(value); break;
      case 'F': v.f = static_cast<jfloat>(value); break;
      case 'D': v.d = static_cast<jdouble>(value); break;
      default: break; // number for an object slot: stays null
      }
    }
    return v;
  }

  template <typename T>
  T CallContext::FromValue(char type, jvalue value)
  {
    if constexpr (std::is_pointer_v<T>)
    {
      return (type == 'L' || type == '[') ? static_cast<T>(value.l) : nullptr;
    }
    else
    {
      static_assert(std::is_arithmetic_v<T>, "JavaHook values must be numbers, bools or jobjects");
      switch (type)
      {
      case 'Z': return static_cast<T>(value.z);
      case 'B': return static_cast<T>(value.b);
      case 'C': return static_cast<T>(value.c);
      case 'S': return static_cast<T>(value.s);
      case 'I': return static_cast<T>(value.i);
      case 'J': return static_cast<T>(value.j);
      case 'F': return static_cast<T>(value.f);
      case 'D': return static_cast<T>(value.d);
      default: return T{};
      }
    }
  }
}
