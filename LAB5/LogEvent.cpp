#include "LogEvent.h"

#include <ctime>
#include <iomanip>
#include <sstream>
#include <utility>

const char* toString(LogLevel level) {
    switch (level) {
    case LogLevel::INFO: return "INFO";
    case LogLevel::WARNING: return "WARNING";
    case LogLevel::ERROR: return "ERROR";
    case LogLevel::ALERT: return "ALERT";
    }
    return "INFO";
}

std::string LogEvent::currentTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    std::ostringstream out;
    out << std::put_time(&local, "%Y-%m-%dT%H:%M:%S");
    return out.str();
}

LogEvent::LogEvent(LogLevel eventLevel, std::string eventSource, std::string eventMessage)
    : timestamp(currentTimestamp()), level(eventLevel),
      source(std::move(eventSource)), message(std::move(eventMessage)) {}

LogEvent::LogEvent(std::string eventTimestamp, LogLevel eventLevel,
                   std::string eventSource, std::string eventMessage)
    : timestamp(std::move(eventTimestamp)), level(eventLevel),
      source(std::move(eventSource)), message(std::move(eventMessage)) {}