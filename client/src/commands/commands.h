#pragma once

#include <functional>
#include <string>
#include <vector>

// Chat commands.
//
// EntityPlayerSP.sendChatMessage is hooked, a message starting with Prefix is cancelled (never reaches the server)
// and run as a command. Commands run on the game thread from inside the hook, the same thread the menu runs on.
//
//   Sponge::Commands::Register({"hello", {"hi"}, "[name]", "Says hello.", [](const Sponge::Commands::Args &args)
//   {
//     Sponge::Commands::Print("Hello " + (args.empty() ? std::string("world") : args[0]) + "!");
//   }});
//
// Typing the prefix twice ("..hi") sends the message to the server without the first prefix.
namespace Sponge::Commands
{
  inline constexpr char Prefix = '.';

  using Args = std::vector<std::string>;

  struct Command
  {
    std::string name;
    std::vector<std::string> aliases;
    std::string usage; // arguments only, e.g. "<module> [key]"
    std::string description;
    std::function<void(const Args &args)> run;
  };

  bool Initialize();
  void Shutdown();

  // Installs the chat hook once the game is ready, call from the module thread
  void Update();

  void Register(Command command);
  const std::vector<Command> &GetCommands();
  const Command *Find(const std::string &name); // name or alias, case insensitive

  // Runs a command line without the prefix. Returns false if there is no such command.
  bool Execute(const std::string &line);

  // Messages in the in-game chat, only seen by the player. Outside a command they fall back to a notification.
  // Minecraft formatting codes work with '&' (&a green, &c red, ...).
  void Print(const std::string &message);
  void PrintError(const std::string &message);
  void PrintUsage(const Command &command);

  void RegisterBuiltins(); // commands/builtins.cpp
}
