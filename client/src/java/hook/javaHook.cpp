#include "javaHook.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <thread>

#include <jni/jvmti.h>

#include "java/env.h"
#include "java/hook/classFile.h"
#include "util/logger.h"

namespace Sponge::JavaHook
{
  struct Listener
  {
    int handle;
    Callback callback;
  };

  struct HookedMethod
  {
    int id = 0;
    std::string className;
    std::string name;
    std::string desc;
    bool isStatic = false;
    std::vector<char> argTypes;
    char retType = 'V';

    jclass clazz = nullptr; // global ref
    jmethodID methodId = nullptr;

    // Swapped as a whole so enter() can grab a snapshot without holding the lock while callbacks run
    std::shared_ptr<const std::vector<Listener>> listeners;
  };
}

namespace
{
  using namespace Sponge::JavaHook;

  JavaVM *g_vm = nullptr;
  jvmtiEnv *g_ti = nullptr;
  jclass g_bridge = nullptr;
  std::vector<jclass> g_loaderBridges; // bridge copies defined in other class loaders, guarded by g_installMutex
  bool g_initialized = false;

  std::atomic<bool> g_enabled{false};
  std::atomic<int> g_activeCalls{0};

  // g_methodsMutex guards the tables below; it's taken by enter() and the class file hook, so never
  // call into the JVM while holding it. g_installMutex serializes Hook/Unhook (which do call into the JVM).
  std::shared_mutex g_methodsMutex;
  std::mutex g_installMutex;
  std::vector<std::shared_ptr<HookedMethod>> g_methods; // index = hook id
  std::map<int, int> g_handles;                         // handle -> hook id
  int g_nextHandle = 1;

  // Removed hooks whose id and class may still be in use by another thread, oldest first
  struct RetiredHook
  {
    std::shared_ptr<HookedMethod> method;
    std::chrono::steady_clock::time_point removedAt;
  };
  std::vector<RetiredHook> g_retired; // guarded by g_installMutex

  // Set by the class file hook on the thread that requested the retransform
  thread_local std::string t_transformError;

  // CallOriginal() marks the next enter() of this id on this thread as a pass-through
  thread_local int t_bypassId = -1;

  // Return value handed from enter() to the retX() call that follows it in the prologue
  thread_local jvalue t_return{};
  thread_local jobject t_returnObject = nullptr; // global ref

  struct Unboxer
  {
    jclass clazz = nullptr;
    jmethodID method = nullptr;
  };
  Unboxer g_unboxers[8];

  int PrimitiveIndex(char type)
  {
    switch (type)
    {
    case 'Z':
      return 0;
    case 'B':
      return 1;
    case 'C':
      return 2;
    case 'S':
      return 3;
    case 'I':
      return 4;
    case 'J':
      return 5;
    case 'F':
      return 6;
    case 'D':
      return 7;
    default:
      return -1;
    }
  }

  struct ActiveCall
  {
    ActiveCall() { g_activeCalls++; }
    ~ActiveCall() { g_activeCalls--; }
  };

  JNIEnv *CurrentEnv()
  {
    if (!g_vm)
      return nullptr;

    JNIEnv *env = nullptr;
    jint result = g_vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
    if (result == JNI_EDETACHED)
      result = g_vm->AttachCurrentThreadAsDaemon(reinterpret_cast<void **>(&env), nullptr);

    return result == JNI_OK ? env : nullptr;
  }

  std::string JvmtiErrorName(jvmtiError err)
  {
    char *name = nullptr;
    if (g_ti && g_ti->GetErrorName(err, &name) == JVMTI_ERROR_NONE && name)
    {
      std::string s = name;
      g_ti->Deallocate(reinterpret_cast<unsigned char *>(name));
      return s;
    }
    return "JVMTI error " + std::to_string(err);
  }

  std::string DescribeException(JNIEnv *env)
  {
    jthrowable ex = env->ExceptionOccurred();
    if (!ex)
      return "";
    env->ExceptionClear();

    std::string text = "Java exception";
    jclass throwable = env->FindClass("java/lang/Throwable");
    jmethodID toString = throwable ? env->GetMethodID(throwable, "toString", "()Ljava/lang/String;") : nullptr;
    if (toString)
    {
      jstring str = static_cast<jstring>(env->CallObjectMethod(ex, toString));
      if (str && !env->ExceptionCheck())
      {
        const char *chars = env->GetStringUTFChars(str, nullptr);
        text = chars;
        env->ReleaseStringUTFChars(str, chars);
      }
      env->ExceptionClear();
      if (str)
        env->DeleteLocalRef(str);
    }
    if (throwable)
      env->DeleteLocalRef(throwable);
    env->DeleteLocalRef(ex);
    return text;
  }

  void JNICALL OnClassFileLoad(jvmtiEnv *ti, JNIEnv *, jclass, jobject, const char *name, jobject,
                               jint length, const unsigned char *data, jint *newLength, unsigned char **newData)
  {
    if (!name)
      return;

    std::vector<Bytecode::MethodPatch> patches;
    {
      std::shared_lock lock(g_methodsMutex);
      for (const std::shared_ptr<HookedMethod> &m : g_methods)
      {
        if (m && m->listeners && !m->listeners->empty() && m->className == name)
          patches.push_back({m->name, m->desc, m->id});
      }
    }

    // No patches: the class is (re)defined from its original bytes, which is how hooks get removed
    if (patches.empty())
      return;

    std::vector<uint8_t> out;
    std::string error;
    if (!Bytecode::PatchClass(data, static_cast<size_t>(length), patches, out, error))
    {
      t_transformError = error;
      LOG_ERROR("JavaHook: failed to patch %s: %s", name, error.c_str());
      return;
    }

    unsigned char *buffer = nullptr;
    if (ti->Allocate(static_cast<jlong>(out.size()), &buffer) != JVMTI_ERROR_NONE)
    {
      t_transformError = "JVMTI Allocate failed";
      return;
    }

    std::memcpy(buffer, out.data(), out.size());
    *newLength = static_cast<jint>(out.size());
    *newData = buffer;
  }

  std::shared_ptr<HookedMethod> GetMethod(int id)
  {
    std::shared_lock lock(g_methodsMutex);
    if (id < 0 || id >= static_cast<int>(g_methods.size()))
      return nullptr;
    return g_methods[id];
  }

  jboolean JNICALL Native_enter(JNIEnv *env, jclass, jint id, jobject self, jobjectArray args)
  {
    if (t_bypassId == id)
    {
      t_bypassId = -1;
      return JNI_FALSE;
    }

    ActiveCall active;
    if (!g_enabled)
      return JNI_FALSE;

    // Lets callbacks use the mapper / SDK, which then run on this thread's env
    Sponge::Java::ScopedThreadEnv scopedEnv(env);

    std::shared_ptr<HookedMethod> method = GetMethod(id);
    if (!method)
      return JNI_FALSE;

    std::shared_ptr<const std::vector<Listener>> listeners;
    {
      std::shared_lock lock(g_methodsMutex);
      listeners = method->listeners;
    }
    if (!listeners || listeners->empty())
      return JNI_FALSE;

    CallContext ctx(env, method.get(), self, args);
    if (env->ExceptionCheck())
      return JNI_FALSE;

    for (const Listener &listener : *listeners)
    {
      try
      {
        listener.callback(ctx);
      }
      catch (const std::exception &e)
      {
        LOG_ERROR("JavaHook: callback for %s.%s threw: %s", method->className.c_str(), method->name.c_str(), e.what());
      }
      catch (...)
      {
        LOG_ERROR("JavaHook: callback for %s.%s threw", method->className.c_str(), method->name.c_str());
      }

      if (ctx.IsCancelled() || env->ExceptionCheck())
        break;
    }

    // Changed arguments live in ctx only: run the original with them ourselves and return its result
    if (!env->ExceptionCheck() && !ctx.IsCancelled() && ctx.ArgsModified())
    {
      jvalue result = ctx.CallOriginal();
      if (!env->ExceptionCheck())
        ctx.SetReturnValue(result);
    }

    // A pending exception propagates out of the hooked method, just like if the original had thrown it
    if (env->ExceptionCheck() || !ctx.IsCancelled())
      return JNI_FALSE;

    jvalue value = ctx.ReturnValue();
    switch (method->retType)
    {
    case 'L':
    case '[':
      t_returnObject = value.l ? env->NewGlobalRef(value.l) : nullptr;
      break;
    case 'Z':
      t_return.i = value.z ? 1 : 0;
      break;
    case 'B':
      t_return.i = value.b;
      break;
    case 'C':
      t_return.i = value.c;
      break;
    case 'S':
      t_return.i = value.s;
      break;
    default:
      t_return = value;
      break;
    }

    return JNI_TRUE;
  }

  jint JNICALL Native_retI(JNIEnv *, jclass) { return t_return.i; }
  jlong JNICALL Native_retJ(JNIEnv *, jclass) { return t_return.j; }
  jfloat JNICALL Native_retF(JNIEnv *, jclass) { return t_return.f; }
  jdouble JNICALL Native_retD(JNIEnv *, jclass) { return t_return.d; }

  jobject JNICALL Native_retA(JNIEnv *env, jclass)
  {
    jobject global = t_returnObject;
    t_returnObject = nullptr;
    if (!global)
      return nullptr;

    jobject local = env->NewLocalRef(global);
    env->DeleteGlobalRef(global);
    return local;
  }

  bool RegisterBridgeNatives(JNIEnv *env, jclass bridge, std::string &error);

  bool SetupBridge(JNIEnv *env, std::string &error)
  {
    // Already defined by an earlier injection? Then only the natives need to be (re)bound.
    jclass bridge = env->FindClass(Bytecode::BRIDGE_CLASS);
    if (!bridge)
    {
      env->ExceptionClear();

      // Defined in the bootstrap loader so every delegating class loader (vanilla, LaunchClassLoader) can see it.
      // Loaders that don't delegate get their own copy from EnsureBridgeFor().
      std::vector<uint8_t> bytes = Bytecode::BuildBridgeClass();
      bridge = env->DefineClass(Bytecode::BRIDGE_CLASS, nullptr, reinterpret_cast<const jbyte *>(bytes.data()),
                                static_cast<jsize>(bytes.size()));
      if (!bridge)
      {
        error = "failed to define bridge class: " + DescribeException(env);
        return false;
      }
    }

    if (!RegisterBridgeNatives(env, bridge, error))
    {
      env->DeleteLocalRef(bridge);
      return false;
    }

    g_bridge = static_cast<jclass>(env->NewGlobalRef(bridge));
    env->DeleteLocalRef(bridge);
    return true;
  }

  // Some class loaders (Lunar's Genesis) don't delegate unknown packages to the bootstrap loader, so classes they
  // define can't see the bootstrap bridge. The JVM looks in a class loader's own classes before asking it to load
  // anything, so a copy of the bridge defined directly in that loader is found by the classes we patch there.
  bool EnsureBridgeFor(JNIEnv *env, jclass target, std::string &error)
  {
    jobject loader = nullptr;
    if (g_ti->GetClassLoader(target, &loader) != JVMTI_ERROR_NONE || !loader)
      return true; // bootstrap: the main bridge is already there

    auto sameLoader = [&](jclass clazz)
    {
      jobject other = nullptr;
      bool same = g_ti->GetClassLoader(clazz, &other) == JVMTI_ERROR_NONE && other && env->IsSameObject(other, loader);
      if (other)
        env->DeleteLocalRef(other);
      return same;
    };

    for (jclass bridge : g_loaderBridges)
    {
      if (sameLoader(bridge))
      {
        env->DeleteLocalRef(loader);
        return true;
      }
    }

    // Left over in this loader by an earlier injection? Then only the natives need to be (re)bound.
    jclass bridge = nullptr;
    {
      jint count = 0;
      jclass *classes = nullptr;
      if (g_ti->GetLoadedClasses(&count, &classes) == JVMTI_ERROR_NONE)
      {
        std::string wanted = std::string("L") + Bytecode::BRIDGE_CLASS + ";";
        for (jint i = 0; i < count; i++)
        {
          if (!bridge)
          {
            char *signature = nullptr;
            if (g_ti->GetClassSignature(classes[i], &signature, nullptr) == JVMTI_ERROR_NONE && signature)
            {
              if (wanted == signature && sameLoader(classes[i]))
                bridge = static_cast<jclass>(env->NewLocalRef(classes[i]));
              g_ti->Deallocate(reinterpret_cast<unsigned char *>(signature));
            }
          }
          env->DeleteLocalRef(classes[i]);
        }
        g_ti->Deallocate(reinterpret_cast<unsigned char *>(classes));
      }
    }

    if (!bridge)
    {
      std::vector<uint8_t> bytes = Bytecode::BuildBridgeClass();
      bridge = env->DefineClass(Bytecode::BRIDGE_CLASS, loader, reinterpret_cast<const jbyte *>(bytes.data()),
                                static_cast<jsize>(bytes.size()));
    }
    env->DeleteLocalRef(loader);

    if (!bridge)
    {
      error = "failed to define bridge class in the target's class loader: " + DescribeException(env);
      return false;
    }

    if (!RegisterBridgeNatives(env, bridge, error))
    {
      env->DeleteLocalRef(bridge);
      return false;
    }

    g_loaderBridges.push_back(static_cast<jclass>(env->NewGlobalRef(bridge)));
    env->DeleteLocalRef(bridge);
    return true;
  }

  bool RegisterBridgeNatives(JNIEnv *env, jclass bridge, std::string &error)
  {
    JNINativeMethod natives[] = {
        {const_cast<char *>("enter"), const_cast<char *>("(ILjava/lang/Object;[Ljava/lang/Object;)Z"), reinterpret_cast<void *>(&Native_enter)},
        {const_cast<char *>("retI"), const_cast<char *>("()I"), reinterpret_cast<void *>(&Native_retI)},
        {const_cast<char *>("retJ"), const_cast<char *>("()J"), reinterpret_cast<void *>(&Native_retJ)},
        {const_cast<char *>("retF"), const_cast<char *>("()F"), reinterpret_cast<void *>(&Native_retF)},
        {const_cast<char *>("retD"), const_cast<char *>("()D"), reinterpret_cast<void *>(&Native_retD)},
        {const_cast<char *>("retA"), const_cast<char *>("()Ljava/lang/Object;"), reinterpret_cast<void *>(&Native_retA)},
    };

    if (env->RegisterNatives(bridge, natives, sizeof(natives) / sizeof(natives[0])) != JNI_OK)
    {
      error = "failed to register bridge natives: " + DescribeException(env);
      return false;
    }

    return true;
  }

  bool SetupUnboxers(JNIEnv *env)
  {
    struct Wrapper
    {
      char type;
      const char *clazz;
      const char *method;
      const char *desc;
    };

    const Wrapper wrappers[] = {
        {'Z', "java/lang/Boolean", "booleanValue", "()Z"},
        {'B', "java/lang/Byte", "byteValue", "()B"},
        {'C', "java/lang/Character", "charValue", "()C"},
        {'S', "java/lang/Short", "shortValue", "()S"},
        {'I', "java/lang/Integer", "intValue", "()I"},
        {'J', "java/lang/Long", "longValue", "()J"},
        {'F', "java/lang/Float", "floatValue", "()F"},
        {'D', "java/lang/Double", "doubleValue", "()D"},
    };

    for (const Wrapper &w : wrappers)
    {
      jclass clazz = env->FindClass(w.clazz);
      if (!clazz)
      {
        env->ExceptionClear();
        return false;
      }

      Unboxer &u = g_unboxers[PrimitiveIndex(w.type)];
      u.clazz = static_cast<jclass>(env->NewGlobalRef(clazz));
      u.method = env->GetMethodID(clazz, w.method, w.desc);
      env->DeleteLocalRef(clazz);

      if (!u.method)
      {
        env->ExceptionClear();
        return false;
      }
    }

    return true;
  }

  void ReleaseUnboxers(JNIEnv *env)
  {
    for (Unboxer &u : g_unboxers)
    {
      if (u.clazz && env)
        env->DeleteGlobalRef(u.clazz);
      u = Unboxer{};
    }
  }

  // Finds an already loaded class by internal name, whatever class loader it came from
  jclass FindLoadedClass(JNIEnv *env, const std::string &className)
  {
    jint count = 0;
    jclass *classes = nullptr;
    if (g_ti->GetLoadedClasses(&count, &classes) != JVMTI_ERROR_NONE)
      return nullptr;

    std::string wanted = "L" + className + ";";
    jclass found = nullptr;

    for (jint i = 0; i < count; i++)
    {
      if (!found)
      {
        char *signature = nullptr;
        if (g_ti->GetClassSignature(classes[i], &signature, nullptr) == JVMTI_ERROR_NONE && signature)
        {
          if (wanted == signature)
            found = static_cast<jclass>(env->NewGlobalRef(classes[i]));
          g_ti->Deallocate(reinterpret_cast<unsigned char *>(signature));
        }
      }
      env->DeleteLocalRef(classes[i]);
    }

    g_ti->Deallocate(reinterpret_cast<unsigned char *>(classes));
    return found;
  }

  bool FindMethod(jclass clazz, const std::string &name, const std::string &desc, jmethodID &methodId, jint &modifiers)
  {
    jint count = 0;
    jmethodID *methods = nullptr;
    if (g_ti->GetClassMethods(clazz, &count, &methods) != JVMTI_ERROR_NONE)
      return false;

    bool found = false;
    for (jint i = 0; i < count && !found; i++)
    {
      char *methodName = nullptr;
      char *methodSig = nullptr;
      if (g_ti->GetMethodName(methods[i], &methodName, &methodSig, nullptr) != JVMTI_ERROR_NONE)
        continue;

      if (name == methodName && desc == methodSig)
      {
        methodId = methods[i];
        found = g_ti->GetMethodModifiers(methods[i], &modifiers) == JVMTI_ERROR_NONE;
      }

      g_ti->Deallocate(reinterpret_cast<unsigned char *>(methodName));
      g_ti->Deallocate(reinterpret_cast<unsigned char *>(methodSig));
    }

    g_ti->Deallocate(reinterpret_cast<unsigned char *>(methods));
    return found;
  }

  // Must be called with g_installMutex held and g_methodsMutex free
  bool Retransform(JNIEnv *env, jclass clazz, std::string &error)
  {
    t_transformError.clear();
    jvmtiError err = g_ti->RetransformClasses(1, &clazz);
    env->ExceptionClear();

    if (!t_transformError.empty())
    {
      error = "bytecode patch failed: " + t_transformError;
      return false;
    }
    if (err != JVMTI_ERROR_NONE)
    {
      error = "RetransformClasses failed: " + JvmtiErrorName(err);
      return false;
    }
    return true;
  }

  void SetError(std::string *out, const std::string &error)
  {
    LOG_ERROR("JavaHook: %s", error.c_str());
    if (out)
      *out = error;
  }

  // Drops a method whose hook couldn't be installed (or was fully removed).
  // Doesn't release method->clazz, callers may still need it to retransform.
  void ForgetMethod(const std::shared_ptr<HookedMethod> &method)
  {
    std::unique_lock lock(g_methodsMutex);
    g_methods[method->id] = nullptr;
    for (auto it = g_handles.begin(); it != g_handles.end();)
      it = it->second == method->id ? g_handles.erase(it) : std::next(it);
  }

  // Forgets a method and queues its id and class for reuse. Must be called with g_installMutex held.
  void RetireMethod(const std::shared_ptr<HookedMethod> &method)
  {
    ForgetMethod(method);
    g_retired.push_back({method, std::chrono::steady_clock::now()});
  }

  // Returns the id of a removed hook, or -1 if none can be reused yet. Must be called with g_installMutex held.
  // enter() keeps the method alive while its callbacks run, so nobody uses it once ours is the last reference.
  // The wait covers threads that are in the old prologue, right before enter().
  int TakeRetiredId(JNIEnv *env)
  {
    auto now = std::chrono::steady_clock::now();
    auto it = std::find_if(g_retired.begin(), g_retired.end(), [&](const RetiredHook &r)
                           { return r.method.use_count() == 1 && now - r.removedAt >= std::chrono::seconds(5); });
    if (it == g_retired.end())
      return -1;

    int id = it->method->id;
    env->DeleteGlobalRef(it->method->clazz);
    g_retired.erase(it);
    return id;
  }
}

Sponge::JavaHook::CallContext::CallContext(JNIEnv *env, const HookedMethod *method, jobject self, jobjectArray boxed)
    : env(env), self(self), method(method)
{
  args.resize(method->argTypes.size());

  for (size_t i = 0; i < args.size(); i++)
  {
    jobject element = boxed ? env->GetObjectArrayElement(boxed, static_cast<jsize>(i)) : nullptr;
    char type = method->argTypes[i];
    int index = PrimitiveIndex(type);

    if (index < 0)
    {
      args[i].l = element; // local ref, lives until enter() returns
      continue;
    }

    const Unboxer &u = g_unboxers[index];
    if (element)
    {
      switch (type)
      {
      case 'Z':
        args[i].z = env->CallBooleanMethod(element, u.method);
        break;
      case 'B':
        args[i].b = env->CallByteMethod(element, u.method);
        break;
      case 'C':
        args[i].c = env->CallCharMethod(element, u.method);
        break;
      case 'S':
        args[i].s = env->CallShortMethod(element, u.method);
        break;
      case 'I':
        args[i].i = env->CallIntMethod(element, u.method);
        break;
      case 'J':
        args[i].j = env->CallLongMethod(element, u.method);
        break;
      case 'F':
        args[i].f = env->CallFloatMethod(element, u.method);
        break;
      case 'D':
        args[i].d = env->CallDoubleMethod(element, u.method);
        break;
      }
      env->DeleteLocalRef(element);
    }
  }
}

const std::string &Sponge::JavaHook::CallContext::ClassName() const { return method->className; }
const std::string &Sponge::JavaHook::CallContext::MethodName() const { return method->name; }
const std::string &Sponge::JavaHook::CallContext::Descriptor() const { return method->desc; }
char Sponge::JavaHook::CallContext::ArgType(int i) const { return method->argTypes.at(i); }
char Sponge::JavaHook::CallContext::ReturnType() const { return method->retType; }

void Sponge::JavaHook::CallContext::SetArgValue(int i, jvalue value)
{
  args.at(i) = value;
  argsModified = true;
}

void Sponge::JavaHook::CallContext::Cancel()
{
  cancelled = true;
  result = jvalue{};
}

void Sponge::JavaHook::CallContext::SetReturnValue(jvalue value)
{
  cancelled = true;
  result = value;
}

jvalue Sponge::JavaHook::CallContext::CallOriginal()
{
  jvalue r{};
  const jvalue *a = args.empty() ? nullptr : args.data();
  jclass c = method->clazz;
  jmethodID m = method->methodId;
  bool s = method->isStatic;

  t_bypassId = method->id;

  switch (method->retType)
  {
  case 'V':
    s ? env->CallStaticVoidMethodA(c, m, a) : env->CallNonvirtualVoidMethodA(self, c, m, a);
    break;
  case 'Z':
    r.z = s ? env->CallStaticBooleanMethodA(c, m, a) : env->CallNonvirtualBooleanMethodA(self, c, m, a);
    break;
  case 'B':
    r.b = s ? env->CallStaticByteMethodA(c, m, a) : env->CallNonvirtualByteMethodA(self, c, m, a);
    break;
  case 'C':
    r.c = s ? env->CallStaticCharMethodA(c, m, a) : env->CallNonvirtualCharMethodA(self, c, m, a);
    break;
  case 'S':
    r.s = s ? env->CallStaticShortMethodA(c, m, a) : env->CallNonvirtualShortMethodA(self, c, m, a);
    break;
  case 'I':
    r.i = s ? env->CallStaticIntMethodA(c, m, a) : env->CallNonvirtualIntMethodA(self, c, m, a);
    break;
  case 'J':
    r.j = s ? env->CallStaticLongMethodA(c, m, a) : env->CallNonvirtualLongMethodA(self, c, m, a);
    break;
  case 'F':
    r.f = s ? env->CallStaticFloatMethodA(c, m, a) : env->CallNonvirtualFloatMethodA(self, c, m, a);
    break;
  case 'D':
    r.d = s ? env->CallStaticDoubleMethodA(c, m, a) : env->CallNonvirtualDoubleMethodA(self, c, m, a);
    break;
  default:
    r.l = s ? env->CallStaticObjectMethodA(c, m, a) : env->CallNonvirtualObjectMethodA(self, c, m, a);
    break;
  }

  t_bypassId = -1;
  return r;
}

bool Sponge::JavaHook::Initialize(JavaVM *vm)
{
  if (g_initialized)
    return true;

  g_vm = vm;
  JNIEnv *env = CurrentEnv();
  if (!env)
  {
    LOG_ERROR("JavaHook: no JNI environment");
    return false;
  }

  // Our own JVMTI environment, so our capabilities and event callbacks don't clash with anyone else's
  if (vm->GetEnv(reinterpret_cast<void **>(&g_ti), JVMTI_VERSION_1_2) != JNI_OK || !g_ti)
  {
    LOG_ERROR("JavaHook: failed to get a JVMTI environment");
    g_ti = nullptr;
    return false;
  }

  jvmtiCapabilities caps{};
  caps.can_retransform_classes = 1;
  jvmtiError err = g_ti->AddCapabilities(&caps);
  if (err != JVMTI_ERROR_NONE)
  {
    LOG_ERROR("JavaHook: can_retransform_classes unavailable: %s", JvmtiErrorName(err).c_str());
    Shutdown();
    return false;
  }

  jvmtiEventCallbacks callbacks{};
  callbacks.ClassFileLoadHook = &OnClassFileLoad;
  g_ti->SetEventCallbacks(&callbacks, sizeof(callbacks));
  g_ti->SetEventNotificationMode(JVMTI_ENABLE, JVMTI_EVENT_CLASS_FILE_LOAD_HOOK, nullptr);

  std::string error;
  if (!SetupUnboxers(env))
  {
    LOG_ERROR("JavaHook: failed to resolve the primitive wrapper classes");
    Shutdown();
    return false;
  }

  if (!SetupBridge(env, error))
  {
    LOG_ERROR("JavaHook: %s", error.c_str());
    Shutdown();
    return false;
  }

  g_initialized = true;
  g_enabled = true;
  LOG_INFO("JavaHook initialized");
  return true;
}

bool Sponge::JavaHook::Shutdown()
{
  JNIEnv *env = CurrentEnv();

  // New calls pass straight through from here on
  g_enabled = false;

  if (g_initialized)
    UnhookAll();

  // Wait for callbacks that were already running when we got here
  auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
  while (g_activeCalls > 0 && std::chrono::steady_clock::now() < deadline)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));

  if (g_activeCalls > 0)
  {
    LOG_ERROR("JavaHook: %d callback(s) still running", g_activeCalls.load());
    return false;
  }

  {
    std::lock_guard install(g_installMutex);
    for (const RetiredHook &retired : g_retired)
      if (env)
        env->DeleteGlobalRef(retired.method->clazz);
    g_retired.clear();
  }

  std::this_thread::sleep_for(std::chrono::milliseconds(5));

  if (env && g_bridge)
  {
    env->UnregisterNatives(g_bridge);
    env->DeleteGlobalRef(g_bridge);
  }
  g_bridge = nullptr;

  {
    std::lock_guard install(g_installMutex);
    for (jclass bridge : g_loaderBridges)
    {
      if (env)
      {
        env->UnregisterNatives(bridge);
        env->DeleteGlobalRef(bridge);
      }
    }
    g_loaderBridges.clear();
  }

  ReleaseUnboxers(env);

  if (g_ti)
  {
    g_ti->SetEventNotificationMode(JVMTI_DISABLE, JVMTI_EVENT_CLASS_FILE_LOAD_HOOK, nullptr);
    g_ti->DisposeEnvironment();
    g_ti = nullptr;
  }

  if (g_initialized)
    LOG_INFO("JavaHook shut down");

  g_initialized = false;
  g_vm = nullptr;

  return true;
}

bool Sponge::JavaHook::IsInitialized()
{
  return g_initialized;
}

int Sponge::JavaHook::Hook(const std::string &className, const std::string &methodName, const std::string &descriptor,
                           Callback callback, std::string *error)
{
  if (!g_initialized)
    return SetError(error, "JavaHook is not initialized"), 0;
  if (!callback)
    return SetError(error, "callback is empty"), 0;
  if (methodName == "<init>" || methodName == "<clinit>")
    return SetError(error, "constructors and static initializers can't be hooked"), 0;

  std::vector<std::string> params;
  std::string ret;
  if (!Bytecode::ParseDescriptor(descriptor, params, ret))
    return SetError(error, "invalid method descriptor '" + descriptor + "'"), 0;

  JNIEnv *env = CurrentEnv();
  if (!env)
    return SetError(error, "no JNI environment on this thread"), 0;

  std::lock_guard install(g_installMutex);

  // Method already hooked: just add another listener, the bytecode is already in place
  {
    std::unique_lock lock(g_methodsMutex);
    for (std::shared_ptr<HookedMethod> &m : g_methods)
    {
      if (m && m->className == className && m->name == methodName && m->desc == descriptor)
      {
        auto listeners = std::make_shared<std::vector<Listener>>(*m->listeners);
        int handle = g_nextHandle++;
        listeners->push_back({handle, std::move(callback)});
        m->listeners = listeners;
        g_handles[handle] = m->id;
        return handle;
      }
    }
  }

  jclass clazz = FindLoadedClass(env, className);
  if (!clazz)
    return SetError(error, "class '" + className + "' is not loaded"), 0;

  jboolean modifiable = JNI_FALSE;
  g_ti->IsModifiableClass(clazz, &modifiable);
  if (!modifiable)
  {
    env->DeleteGlobalRef(clazz);
    return SetError(error, "class '" + className + "' can't be modified (array or primitive?)"), 0;
  }

  jmethodID methodId = nullptr;
  jint modifiers = 0;
  if (!FindMethod(clazz, methodName, descriptor, methodId, modifiers))
  {
    env->DeleteGlobalRef(clazz);
    return SetError(error, "method " + methodName + descriptor + " not found in '" + className + "'"), 0;
  }

  if (modifiers & (0x0100 | 0x0400)) // native | abstract
  {
    env->DeleteGlobalRef(clazz);
    return SetError(error, methodName + descriptor + " is native or abstract and has no bytecode to hook"), 0;
  }

  std::string bridgeError;
  if (!EnsureBridgeFor(env, clazz, bridgeError))
  {
    env->DeleteGlobalRef(clazz);
    return SetError(error, bridgeError), 0;
  }

  int id = TakeRetiredId(env);
  if (id < 0 && static_cast<int>(g_methods.size()) > Bytecode::MAX_HOOK_ID)
  {
    env->DeleteGlobalRef(clazz);
    return SetError(error, "too many hooks"), 0;
  }

  auto method = std::make_shared<HookedMethod>();
  method->className = className;
  method->name = methodName;
  method->desc = descriptor;
  method->isStatic = (modifiers & 0x0008) != 0;
  for (const std::string &p : params)
    method->argTypes.push_back(p[0]);
  method->retType = ret[0];
  method->clazz = clazz;
  method->methodId = methodId;

  int handle;
  {
    std::unique_lock lock(g_methodsMutex);
    handle = g_nextHandle++;
    method->id = id >= 0 ? id : static_cast<int>(g_methods.size());
    method->listeners = std::make_shared<std::vector<Listener>>(std::vector<Listener>{{handle, std::move(callback)}});
    if (id >= 0)
      g_methods[id] = method;
    else
      g_methods.push_back(method);
    g_handles[handle] = method->id;
  }

  std::string transformError;
  if (!Retransform(env, clazz, transformError))
  {
    // A failed patch leaves the class with its original bytes, so retransform again
    // without this method to bring back any other hooks in the same class
    RetireMethod(method);
    std::string ignored;
    Retransform(env, clazz, ignored);
    return SetError(error, className + "." + methodName + descriptor + ": " + transformError), 0;
  }

  LOG_INFO("JavaHook: hooked %s.%s%s", className.c_str(), methodName.c_str(), descriptor.c_str());
  return handle;
}

bool Sponge::JavaHook::Unhook(int handle, std::string *error)
{
  if (!g_initialized)
    return SetError(error, "JavaHook is not initialized"), false;

  JNIEnv *env = CurrentEnv();
  if (!env)
    return SetError(error, "no JNI environment on this thread"), false;

  std::lock_guard install(g_installMutex);

  std::shared_ptr<HookedMethod> method;
  bool lastListener = false;
  {
    std::unique_lock lock(g_methodsMutex);
    auto it = g_handles.find(handle);
    if (it == g_handles.end())
      return SetError(error, "unknown hook handle " + std::to_string(handle)), false;

    method = g_methods[it->second];
    g_handles.erase(it);

    auto listeners = std::make_shared<std::vector<Listener>>();
    for (const Listener &l : *method->listeners)
      if (l.handle != handle)
        listeners->push_back(l);

    lastListener = listeners->empty();
    method->listeners = listeners;
  }

  if (!lastListener)
    return true;

  // No listeners left: the class file hook skips this method, so retransforming restores its original code
  std::string transformError;
  bool restored = Retransform(env, method->clazz, transformError);
  RetireMethod(method);

  if (!restored)
    return SetError(error, "failed to restore " + method->className + "." + method->name + ": " + transformError), false;

  LOG_INFO("JavaHook: unhooked %s.%s%s", method->className.c_str(), method->name.c_str(), method->desc.c_str());
  return true;
}

void Sponge::JavaHook::UnhookAll()
{
  JNIEnv *env = CurrentEnv();
  if (!g_initialized || !env)
    return;

  std::lock_guard install(g_installMutex);

  std::vector<std::shared_ptr<HookedMethod>> methods;
  {
    std::unique_lock lock(g_methodsMutex);
    for (const std::shared_ptr<HookedMethod> &m : g_methods)
    {
      if (!m)
        continue;
      m->listeners = std::make_shared<std::vector<Listener>>();
      methods.push_back(m);
    }
    g_handles.clear();
  }

  // No listeners left anywhere, so one retransform restores every method in a class
  std::vector<jclass> restored;
  for (const std::shared_ptr<HookedMethod> &method : methods)
  {
    if (std::any_of(restored.begin(), restored.end(), [&](jclass c) { return env->IsSameObject(c, method->clazz); }))
      continue;

    std::string error;
    if (!Retransform(env, method->clazz, error))
      LOG_ERROR("JavaHook: failed to restore %s: %s", method->className.c_str(), error.c_str());
    restored.push_back(method->clazz);
  }

  for (const std::shared_ptr<HookedMethod> &method : methods)
    RetireMethod(method);
}
