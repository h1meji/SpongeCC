#include "commands.h"
#include "pch.h"

#include "sponge.h"
#include "java/java.h"
#include "java/hook/javaHook.h"
#include "notification/notification.h"
#include "sdk/clientCache.h"
#include "util/logger.h"

namespace
{
  using namespace Sponge;

  // JNI IDs used on the game thread, resolved on the module thread. Classes are the mapper's global refs.
  struct ChatIds
  {
    jclass minecraftClass = nullptr;
    jclass chatTextClass = nullptr;
    jfieldID theMinecraft = nullptr;
    jfieldID thePlayer = nullptr;
    jmethodID chatTextInit = nullptr;
    jmethodID addChatMessage = nullptr;
  };

  ChatIds g_ids;
  std::vector<Commands::Command> g_commands;

  int g_handle = 0;
  bool g_installFailed = false;

  // Env of the game thread while a command runs, Print() needs it
  thread_local JNIEnv *t_env = nullptr;

  std::string ToLower(std::string s)
  {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return s;
  }

  // Splits on whitespace, "quoted text" stays one argument
  Commands::Args Tokenize(const std::string &line)
  {
    Commands::Args args;
    std::string current;
    bool quoted = false, hasToken = false;

    for (char c : line)
    {
      if (c == '"')
      {
        quoted = !quoted;
        hasToken = true;
      }
      else if (!quoted && std::isspace((unsigned char)c))
      {
        if (hasToken)
          args.push_back(std::move(current));
        current.clear();
        hasToken = false;
      }
      else
      {
        current += c;
        hasToken = true;
      }
    }

    if (hasToken)
      args.push_back(std::move(current));

    return args;
  }

  // '&' codes to Minecraft's section sign (U+00A7, same bytes in modified UTF-8)
  std::string Colorize(const std::string &s)
  {
    static const std::string codes = "0123456789abcdefklmnor";
    std::string out;
    out.reserve(s.size() + 8);

    for (size_t i = 0; i < s.size(); i++)
    {
      if (s[i] == '&' && i + 1 < s.size() && codes.find((char)std::tolower((unsigned char)s[i + 1])) != std::string::npos)
        out += "\xC2\xA7";
      else
        out += s[i];
    }
    return out;
  }

  std::string StripCodes(const std::string &s)
  {
    std::string out;
    for (size_t i = 0; i < s.size(); i++)
    {
      if (s[i] == '&' && i + 1 < s.size())
      {
        i++;
        continue;
      }
      out += s[i];
    }
    return out;
  }

  bool PrepareIds()
  {
    JNIMapper *m = Java::mapper.get();
    ChatIds &i = g_ids;

    i.minecraftClass = m->GetClass("Minecraft");
    i.chatTextClass = m->GetClass("ChatComponentText");
    i.theMinecraft = m->GetFieldID("Minecraft", "theMinecraft").fieldId;
    i.thePlayer = m->GetFieldID("Minecraft", "thePlayer").fieldId;
    i.chatTextInit = m->GetMethodID("ChatComponentText", "init").methodId;
    i.addChatMessage = m->GetMethodID("Entity", "addChatMessage").methodId;

    return i.minecraftClass && i.chatTextClass && i.theMinecraft && i.thePlayer && i.chatTextInit && i.addChatMessage;
  }

  // Runs on the game thread
  void OnSendChatMessage(JavaHook::CallContext &ctx)
  {
    JNIEnv *env = ctx.env;
    jstring jmessage = (jstring)ctx.Arg<jobject>(0);
    if (!jmessage)
      return;

    const char *chars = env->GetStringUTFChars(jmessage, nullptr);
    if (!chars)
    {
      env->ExceptionClear();
      return;
    }
    std::string message(chars);
    env->ReleaseStringUTFChars(jmessage, chars);

    if (message.empty() || message[0] != Commands::Prefix)
      return;

    // "..text" escapes the prefix, the server gets ".text"
    if (message.size() > 1 && message[1] == Commands::Prefix)
    {
      ctx.SetArg(0, (jobject)env->NewStringUTF(message.c_str() + 1));
      return;
    }

    ctx.Cancel();

    if (env->PushLocalFrame(64) != 0)
    {
      env->ExceptionClear();
      return;
    }

    t_env = env;
    std::string line = message.substr(1);
    if (!Commands::Execute(line))
    {
      Commands::Args args = Tokenize(line);
      Commands::PrintError("Unknown command '" + (args.empty() ? std::string() : args[0]) + "', try &f" + Commands::Prefix + "help");
    }
    t_env = nullptr;

    if (env->ExceptionCheck())
      env->ExceptionClear();
    env->PopLocalFrame(nullptr);
  }

  void Install()
  {
    if (!PrepareIds())
    {
      g_installFailed = true;
      LOG_ERROR("Commands: failed to resolve the needed classes/fields/methods");
      Notification::AddNotification("COMMANDS: MISSING MAPPINGS, COMMANDS WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
      return;
    }

    JNIMapper *m = Java::mapper.get();
    std::string error;
    g_handle = JavaHook::Hook(
        m->GetClassPath("EntityPlayerSP"),
        m->GetMethodName("EntityPlayerSP", "sendChatMessage"),
        m->GetMethodDescriptor("EntityPlayerSP", "sendChatMessage"),
        OnSendChatMessage,
        &error);

    if (!g_handle)
    {
      g_installFailed = true;
      LOG_ERROR("Commands: failed to hook sendChatMessage: %s", error.c_str());
      Notification::AddNotification("COMMANDS: FAILED TO HOOK, COMMANDS WON'T WORK", ImVec4(1.f, 0.f, 0.f, 1.f), 6.f);
    }
  }
}

bool Sponge::Commands::Initialize()
{
  RegisterBuiltins();
  return true;
}

void Sponge::Commands::Shutdown()
{
  if (g_handle)
    JavaHook::Unhook(g_handle);
  g_handle = 0;
}

void Sponge::Commands::Update()
{
  if (!g_handle && !g_installFailed && JavaHook::IsInitialized() && ClientCache::isInGame)
    Install();
}

void Sponge::Commands::Register(Command command)
{
  g_commands.push_back(std::move(command));
}

const std::vector<Sponge::Commands::Command> &Sponge::Commands::GetCommands()
{
  return g_commands;
}

const Sponge::Commands::Command *Sponge::Commands::Find(const std::string &name)
{
  std::string lower = ToLower(name);

  for (const Command &command : g_commands)
  {
    if (ToLower(command.name) == lower)
      return &command;

    for (const std::string &alias : command.aliases)
    {
      if (ToLower(alias) == lower)
        return &command;
    }
  }

  return nullptr;
}

bool Sponge::Commands::Execute(const std::string &line)
{
  Args args = Tokenize(line);
  if (args.empty())
    return false;

  const Command *command = Find(args[0]);
  if (!command)
    return false;

  args.erase(args.begin());

  try
  {
    command->run(args);
  }
  catch (const std::exception &e)
  {
    LOG_ERROR("Command '%s' failed: %s", command->name.c_str(), e.what());
    PrintError(std::string("Command failed: ") + e.what());
  }

  return true;
}

void Sponge::Commands::Print(const std::string &message)
{
  JNIEnv *env = t_env;
  const ChatIds &i = g_ids;

  jobject player = nullptr;
  if (env && i.addChatMessage)
  {
    jobject mc = env->GetStaticObjectField(i.minecraftClass, i.theMinecraft);
    player = mc ? env->GetObjectField(mc, i.thePlayer) : nullptr;
    if (mc)
      env->DeleteLocalRef(mc);
  }

  if (!player)
  {
    Notification::AddNotification(StripCodes(message), ImVec4(1.f, 1.f, 1.f, 1.f));
    return;
  }

  std::string text = Colorize(std::string("&8[&e") + ClientName + "&8] &7" + message);
  jstring jtext = env->NewStringUTF(text.c_str());
  jobject component = jtext ? env->NewObject(i.chatTextClass, i.chatTextInit, jtext) : nullptr;
  if (component)
    env->CallVoidMethod(player, i.addChatMessage, component);

  if (env->ExceptionCheck())
    env->ExceptionClear();

  if (component)
    env->DeleteLocalRef(component);
  if (jtext)
    env->DeleteLocalRef(jtext);
  env->DeleteLocalRef(player);
}

void Sponge::Commands::PrintError(const std::string &message)
{
  Print("&c" + message);
}

void Sponge::Commands::PrintUsage(const Command &command)
{
  PrintError("Usage: " + std::string(1, Prefix) + command.name + (command.usage.empty() ? "" : " " + command.usage));
}
