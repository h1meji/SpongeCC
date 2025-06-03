#pragma once

#include <cstdarg>

#include <iostream>
#include <string>

#include <windows.h>

class Logger
{
public:
  enum class Level
  {
    DEBUG,
    INFO,
    WARN,
    ERR
  };

  static void Log(Level level, const char *format, ...)
  {
#ifndef NDEBUG
    if (!m_instance)
    {
      Logger();
    }

    std::va_list args;
    va_start(args, format);
    char messageBuffer[1024];
    std::vsnprintf(messageBuffer, sizeof(messageBuffer), format, args);
    va_end(args);

    std::string logMessage = "[" + GetTimestamp() + "] [" + LogLevelToString(level) + "] " + messageBuffer;
    std::cout << logMessage << std::endl;
#endif
  }

  Logger()
  {
#ifndef NDEBUG
    AllocConsole();
    SetConsoleTitle(TEXT("SpongeCC - by Himeji"));

    freopen_s(&m_out, "CONOUT$", "w", stdout);
    freopen_s(&m_err, "CONOUT$", "w", stderr);
#endif

    m_instance = this;

#ifndef NDEBUG
    std::cout << ">>> SpongeCC <<<\n"
              << std::endl;
#endif
  }

  void Shutdown()
  {
#ifndef NDEBUG
    if (m_out != nullptr)
      fclose(m_out);
    if (m_err != nullptr)
      fclose(m_err);
    FreeConsole();
#endif

    m_instance = nullptr;
  }

  static Logger *GetInstance()
  {
    if (!m_instance)
    {
      m_instance = new Logger();
    }
    return m_instance;
  }

private:
  static std::string GetTimestamp()
  {
    std::time_t now = std::time(nullptr);
    struct tm timeInfo;
    localtime_s(&timeInfo, &now);

    char buffer[80];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeInfo);
    return std::string(buffer);
  }

  static std::string LogLevelToString(Level level)
  {
    switch (level)
    {
    case Level::DEBUG:
      return "d";
    case Level::INFO:
      return "i";
    case Level::WARN:
      return "*";
    case Level::ERR:
      return "!";
    default:
      return "?";
    }
  }

private:
  static Logger *m_instance;
  static inline FILE *m_out = nullptr;
  static inline FILE *m_err = nullptr;
};

#define LOG_DEBUG(message, ...) Logger::Log(Logger::Level::DEBUG, message, ##__VA_ARGS__)
#define LOG_INFO(message, ...) Logger::Log(Logger::Level::INFO, message, ##__VA_ARGS__)
#define LOG_WARNING(message, ...) Logger::Log(Logger::Level::WARN, message, ##__VA_ARGS__)
#define LOG_ERROR(message, ...) Logger::Log(Logger::Level::ERR, message, ##__VA_ARGS__)

inline Logger *Logger::m_instance = nullptr;