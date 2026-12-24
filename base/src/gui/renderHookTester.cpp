#include "gui.h"
#include "pch.h"

#include <atomic>
#include <deque>
#include <mutex>

#include "java/java.h"
#include "java/hook/classFile.h"
#include "java/hook/javaHook.h"

// Small window to try JavaHook on any method: log calls and their arguments, override arguments,
// cancel calls or change what they return.
namespace
{
  using namespace Sponge;

  enum Mode
  {
    MODE_LOG,
    MODE_CANCEL,
    MODE_RETURN,
    MODE_MODIFY,
  };

  const char *modeNames[] = {"Log only", "Cancel", "Return value", "Call original, return value"};

  struct ArgSlot
  {
    std::string type; // descriptor, e.g. "I" or "Ljava/lang/String;"
    bool override = false;
    std::string value;
    char buffer[128] = "";
    std::string last; // value the caller passed on the last call
  };

  struct TestHook
  {
    int handle = 0;
    std::string label;
    std::string retDesc = "V";

    std::atomic<int> mode{MODE_LOG};
    std::atomic<bool> logCalls{false};
    std::atomic<uint64_t> calls{0};

    std::mutex mutex; // guards everything below (GUI thread vs. hooked thread)
    std::string value;
    char valueBuffer[128] = "";
    std::vector<ArgSlot> args;
    std::string lastOriginal;
  };

  std::vector<std::shared_ptr<TestHook>> hooks;

  std::mutex logMutex;
  std::deque<std::string> logLines;

  void AddLog(const std::string &line)
  {
    std::lock_guard lock(logMutex);
    logLines.push_back(line);
    while (logLines.size() > 200)
      logLines.pop_front();
  }

  std::string FormatValue(JNIEnv *env, char type, jvalue v)
  {
    switch (type)
    {
    case 'V': return "void";
    case 'Z': return v.z ? "true" : "false";
    case 'B': return std::to_string(v.b);
    case 'C': return std::string("'") + static_cast<char>(v.c) + "'";
    case 'S': return std::to_string(v.s);
    case 'I': return std::to_string(v.i);
    case 'J': return std::to_string(v.j);
    case 'F': return std::to_string(v.f);
    case 'D': return std::to_string(v.d);
    }

    if (!v.l)
      return "null";

    // Strings show their text, everything else its class name; no other Java code is run
    std::string text;
    jclass stringClass = env->FindClass("java/lang/String");
    if (stringClass && env->IsInstanceOf(v.l, stringClass))
    {
      const char *chars = env->GetStringUTFChars(static_cast<jstring>(v.l), nullptr);
      text = "\"" + std::string(chars) + "\"";
      env->ReleaseStringUTFChars(static_cast<jstring>(v.l), chars);
    }
    else
    {
      jclass objectClass = env->GetObjectClass(v.l);
      jclass classClass = env->FindClass("java/lang/Class");
      jmethodID getName = env->GetMethodID(classClass, "getName", "()Ljava/lang/String;");
      jstring name = static_cast<jstring>(env->CallObjectMethod(objectClass, getName));
      if (name && !env->ExceptionCheck())
      {
        const char *chars = env->GetStringUTFChars(name, nullptr);
        text = std::string("<") + chars + ">";
        env->ReleaseStringUTFChars(name, chars);
        env->DeleteLocalRef(name);
      }
      env->ExceptionClear();
      env->DeleteLocalRef(classClass);
      env->DeleteLocalRef(objectClass);
    }
    if (stringClass)
      env->DeleteLocalRef(stringClass);
    return text;
  }

  std::string FormatArgs(JavaHook::CallContext &ctx)
  {
    std::string out;
    for (int i = 0; i < ctx.ArgCount(); i++)
    {
      if (i)
        out += ", ";
      out += FormatValue(ctx.env, ctx.ArgType(i), ctx.ArgValue(i));
    }
    return out;
  }

  // Parses the user's text into a value of type `desc`. Fails for objects other than String/null
  // and for numbers that don't parse, so a typo never feeds the game garbage.
  bool ParseValue(JNIEnv *env, const std::string &desc, const std::string &text, jvalue &out)
  {
    out = jvalue{};
    try
    {
      switch (desc[0])
      {
      case 'Z':
        if (text != "true" && text != "false" && text != "1" && text != "0")
          return false;
        out.z = (text == "true" || text == "1") ? JNI_TRUE : JNI_FALSE;
        return true;
      case 'C':
        if (text.empty())
          return false;
        out.c = static_cast<jchar>(text[0]);
        return true;
      case 'B': case 'S': case 'I':
        out = JavaHook::CallContext::ToValue(desc[0], std::stoi(text));
        return true;
      case 'J': out.j = std::stoll(text); return true;
      case 'F': out.f = std::stof(text); return true;
      case 'D': out.d = std::stod(text); return true;
      case 'L': case '[':
        if (text == "null")
          return true;
        if (desc == "Ljava/lang/String;")
        {
          out.l = env->NewStringUTF(text.c_str());
          return true;
        }
        return false;
      }
    }
    catch (...)
    {
    }
    return false;
  }

  void OnCall(const std::shared_ptr<TestHook> &hook, JavaHook::CallContext &ctx)
  {
    uint64_t n = ++hook->calls;
    std::string args = FormatArgs(ctx);

    std::string value;
    std::vector<std::pair<int, std::string>> overrides;
    {
      std::lock_guard lock(hook->mutex);
      value = hook->value;
      for (int i = 0; i < ctx.ArgCount() && i < static_cast<int>(hook->args.size()); i++)
      {
        ArgSlot &slot = hook->args[i];
        slot.last = FormatValue(ctx.env, ctx.ArgType(i), ctx.ArgValue(i));
        if (slot.override)
          overrides.emplace_back(i, slot.value);
      }
    }

    // Overridden args: the original (or CallOriginal below) runs with these instead
    std::string changed;
    for (const auto &[i, text] : overrides)
    {
      jvalue v;
      if (ParseValue(ctx.env, hook->args[i].type, text, v))
      {
        ctx.SetArgValue(i, v);
        changed += " arg" + std::to_string(i) + "=" + FormatValue(ctx.env, ctx.ArgType(i), v);
      }
    }

    std::string original;
    char retType = hook->retDesc[0];
    switch (hook->mode.load())
    {
    case MODE_CANCEL:
      ctx.Cancel();
      break;
    case MODE_RETURN:
    {
      jvalue v;
      if (ParseValue(ctx.env, hook->retDesc, value, v))
        ctx.SetReturnValue(v);
      break;
    }
    case MODE_MODIFY:
    {
      jvalue result = ctx.CallOriginal();
      if (ctx.env->ExceptionCheck())
        return; // original threw, let it propagate
      original = FormatValue(ctx.env, retType, result);
      jvalue v;
      ctx.SetReturnValue(ParseValue(ctx.env, hook->retDesc, value, v) ? v : result);
      break;
    }
    default:
      break;
    }

    if (!original.empty())
    {
      std::lock_guard lock(hook->mutex);
      hook->lastOriginal = original;
    }

    if (hook->logCalls)
    {
      std::string line = "#" + std::to_string(n) + " " + hook->label + "(" + args + ")";
      if (!changed.empty())
        line += " overridden:" + changed;
      if (!original.empty())
        line += " original=" + original;
      if (ctx.IsCancelled())
        line += " -> " + FormatValue(ctx.env, retType, ctx.ReturnValue());
      AddLog(line);
    }
  }

  void InstallHook(const std::string &className, const std::string &methodName, const std::string &desc,
                   int mode, const std::string &value, bool logCalls, std::string &error)
  {
    std::vector<std::string> params;
    std::string ret;
    if (!JavaHook::Bytecode::ParseDescriptor(desc, params, ret))
    {
      error = "invalid method descriptor '" + desc + "'";
      return;
    }

    auto hook = std::make_shared<TestHook>();
    hook->label = className + "." + methodName + desc;
    hook->retDesc = ret;
    hook->mode = mode;
    hook->logCalls = logCalls;
    hook->value = value;
    snprintf(hook->valueBuffer, sizeof(hook->valueBuffer), "%s", value.c_str());
    for (const std::string &p : params)
    {
      ArgSlot slot; // other members keep their defaults
      slot.type = p;
      hook->args.push_back(std::move(slot));
    }

    std::weak_ptr<TestHook> weak = hook;
    hook->handle = JavaHook::Hook(className, methodName, desc, [weak](JavaHook::CallContext &ctx)
                                  {
                                    if (auto h = weak.lock())
                                      OnCall(h, ctx); }, &error);

    if (hook->handle)
    {
      error.clear();
      hooks.push_back(hook);
      AddLog("hooked " + hook->label);
    }
  }

  // "Ljava/lang/String;" -> "String", "[I" -> "int[]"
  std::string ShortType(const std::string &desc)
  {
    switch (desc[0])
    {
    case 'Z': return "boolean";
    case 'B': return "byte";
    case 'C': return "char";
    case 'S': return "short";
    case 'I': return "int";
    case 'J': return "long";
    case 'F': return "float";
    case 'D': return "double";
    case 'V': return "void";
    case '[': return ShortType(desc.substr(1)) + "[]";
    }
    std::string name = desc.substr(1, desc.size() - 2);
    size_t slash = name.rfind('/');
    return slash == std::string::npos ? name : name.substr(slash + 1);
  }

  void RenderArguments(TestHook &hook)
  {
    std::lock_guard lock(hook.mutex);
    if (hook.args.empty())
    {
      ImGui::TextDisabled("no arguments");
      return;
    }

    if (!ImGui::BeginTable("args", 4, ImGuiTableFlags_SizingStretchProp))
      return;

    for (size_t i = 0; i < hook.args.size(); i++)
    {
      ArgSlot &slot = hook.args[i];
      ImGui::PushID(static_cast<int>(i));
      ImGui::TableNextRow();

      ImGui::TableNextColumn();
      ImGui::Text("%zu: %s", i, ShortType(slot.type).c_str());
      ImGui::SetItemTooltip("%s", slot.type.c_str());

      ImGui::TableNextColumn();
      ImGui::TextUnformatted(slot.last.empty() ? "-" : slot.last.c_str());

      ImGui::TableNextColumn();
      ImGui::Checkbox("override", &slot.override);

      ImGui::TableNextColumn();
      ImGui::BeginDisabled(!slot.override);
      ImGui::SetNextItemWidth(-FLT_MIN);
      if (ImGui::InputText("##value", slot.buffer, sizeof(slot.buffer)))
        slot.value = slot.buffer;
      bool isObject = slot.type[0] == 'L' || slot.type[0] == '[';
      if (isObject && slot.type != "Ljava/lang/String;")
        ImGui::SetItemTooltip("Only null can be passed for this type");
      ImGui::EndDisabled();

      ImGui::PopID();
    }

    ImGui::EndTable();
  }
}

void Sponge::Gui::RenderHookTester()
{
  ImGui::SetNextWindowSize(ImVec2(680, 560), ImGuiCond_FirstUseEver);
  if (!ImGui::Begin("Java Hook Tester"))
  {
    ImGui::End();
    return;
  }

  if (!JavaHook::IsInitialized())
  {
    ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "JavaHook is not initialized (see log)");
    ImGui::End();
    return;
  }

  static char className[256] = "";
  static char methodName[128] = "";
  static char descriptor[256] = "";
  static int mode = MODE_LOG;
  static char value[128] = "";
  static bool logCalls = true;
  static std::string error;
  static int preset = -1;
  static std::vector<MappedMethod> presets;

  if (presets.empty() && Java::mapper)
    presets = Java::mapper->GetMappedMethods();

  // Target
  ImGui::SeparatorText("Target");
  if (ImGui::BeginCombo("Mapped method", preset >= 0 ? presets[preset].key.c_str() : "<pick or type below>"))
  {
    for (int i = 0; i < static_cast<int>(presets.size()); i++)
    {
      std::string item = presets[i].key + "  " + presets[i].desc;
      if (ImGui::Selectable(item.c_str(), preset == i))
      {
        preset = i;
        snprintf(className, sizeof(className), "%s", presets[i].className.c_str());
        snprintf(methodName, sizeof(methodName), "%s", presets[i].name.c_str());
        snprintf(descriptor, sizeof(descriptor), "%s", presets[i].desc.c_str());
      }
    }
    ImGui::EndCombo();
  }

  ImGui::InputText("Class", className, sizeof(className));
  ImGui::SetItemTooltip("JVM internal name, e.g. net/minecraft/client/Minecraft or obfuscated ave");
  ImGui::InputText("Method", methodName, sizeof(methodName));
  ImGui::InputText("Descriptor", descriptor, sizeof(descriptor));
  ImGui::SetItemTooltip("e.g. ()I, (IF)V, (Ljava/lang/String;)Z");

  // Behaviour
  ImGui::SeparatorText("Behaviour");
  ImGui::Combo("Mode", &mode, modeNames, IM_ARRAYSIZE(modeNames));
  if (mode == MODE_RETURN || mode == MODE_MODIFY)
  {
    ImGui::InputText("Value", value, sizeof(value));
    ImGui::SetItemTooltip("Number, true/false, text for String methods, or null");
  }
  ImGui::Checkbox("Log every call", &logCalls);

  if (ImGui::Button("Hook"))
    InstallHook(className, methodName, descriptor, mode, value, logCalls, error);

  if (!error.empty())
    ImGui::TextColored(ImVec4(1, 0.4f, 0.4f, 1), "%s", error.c_str());

  // Active hooks
  ImGui::SeparatorText("Active hooks");
  if (hooks.empty())
    ImGui::TextDisabled("none");

  if (!hooks.empty() && ImGui::BeginTable("hooks", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable))
  {
    ImGui::TableSetupColumn("Method / arguments", ImGuiTableColumnFlags_WidthStretch, 3.0f);
    ImGui::TableSetupColumn("Mode / return", ImGuiTableColumnFlags_WidthStretch, 1.5f);
    ImGui::TableSetupColumn("Calls", ImGuiTableColumnFlags_WidthFixed, 60);
    ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, 60);
    ImGui::TableHeadersRow();

    for (size_t i = 0; i < hooks.size(); i++)
    {
      std::shared_ptr<TestHook> &hook = hooks[i];
      ImGui::PushID(hook->handle);
      ImGui::TableNextRow();

      ImGui::TableNextColumn();
      ImGui::TextUnformatted(hook->label.c_str());
      if (ImGui::TreeNodeEx("Arguments", ImGuiTreeNodeFlags_DefaultOpen))
      {
        RenderArguments(*hook);
        ImGui::TreePop();
      }

      // mode and return value can be changed live
      ImGui::TableNextColumn();
      int hookMode = hook->mode;
      ImGui::SetNextItemWidth(-FLT_MIN);
      if (ImGui::Combo("##mode", &hookMode, modeNames, IM_ARRAYSIZE(modeNames)))
        hook->mode = hookMode;
      {
        std::lock_guard lock(hook->mutex);
        if (hookMode == MODE_RETURN || hookMode == MODE_MODIFY)
        {
          ImGui::SetNextItemWidth(-FLT_MIN);
          if (ImGui::InputText("##value", hook->valueBuffer, sizeof(hook->valueBuffer)))
            hook->value = hook->valueBuffer;
          ImGui::SetItemTooltip("Return value (%s)", ShortType(hook->retDesc).c_str());
        }
        if (!hook->lastOriginal.empty())
          ImGui::TextWrapped("original: %s", hook->lastOriginal.c_str());
      }
      bool hookLog = hook->logCalls;
      if (ImGui::Checkbox("log", &hookLog))
        hook->logCalls = hookLog;

      ImGui::TableNextColumn();
      ImGui::Text("%llu", static_cast<unsigned long long>(hook->calls.load()));

      ImGui::TableNextColumn();
      bool remove = ImGui::Button("Unhook");

      ImGui::PopID();

      if (remove)
      {
        std::string unhookError;
        if (JavaHook::Unhook(hook->handle, &unhookError))
          AddLog("unhooked " + hook->label);
        else
          error = unhookError;
        hooks.erase(hooks.begin() + i);
        i--;
      }
    }

    ImGui::EndTable();
  }

  // Call log
  ImGui::SeparatorText("Call log");
  if (ImGui::Button("Clear"))
  {
    std::lock_guard lock(logMutex);
    logLines.clear();
  }

  ImGui::BeginChild("log", ImVec2(0, 0), ImGuiChildFlags_Borders);
  {
    std::lock_guard lock(logMutex);
    for (const std::string &line : logLines)
      ImGui::TextUnformatted(line.c_str());
  }
  if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
    ImGui::SetScrollHereY(1.0f);
  ImGui::EndChild();

  ImGui::End();
}
