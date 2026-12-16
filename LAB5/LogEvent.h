#pragma once

#include <string>

enum class LogLevel { INFO, WARNING, ERROR, ALERT };

const char* toString(LogLevel level);

struct LogEvent {
    std::string timestamp;   // ISO 8601 local time: YYYY-MM-DDTHH:mm:ss
    LogLevel level = LogLevel::INFO;
    std::string source;
    std::string message;

    LogEvent() = default;
    LogEvent(LogLevel eventLevel, std::string eventSource, std::string eventMessage);
    LogEvent(std::string eventTimestamp, LogLevel eventLevel,
             std::string eventSource, std::string eventMessage);

    static std::string currentTimestamp();
};