#pragma once

#include <array>
#include <cstddef>
#include <memory>
#include <string>

#include "ILogger.h"

// Сохраняет статистику старого простого приёмника событий из ЛР2–3.
enum class LogSource { ENV = 0, OBJECT, MODULE, CENTER };

// Прокси реализует интерфейс ILogger и в рантайме переключает получателя
// и форматтер. Статические log(...) оставлены как совместимый вход для ЛР1–3.
class LoggingProxy final : public ILogger {
public:
    LoggingProxy();
    ~LoggingProxy() override = default;

    LoggingProxy(const LoggingProxy&) = delete;
    LoggingProxy& operator=(const LoggingProxy&) = delete;

    static LoggingProxy& global();

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;

    void setLogger(std::unique_ptr<ILogger> logger);
    bool setLoggerFromString(const std::string& type, const std::string& filename,
                             std::string& error);
    bool setFormatterFromString(const std::string& type, std::string& error);
    const std::string& loggerName() const { return loggerName_; }
    const std::string& formatterName() const { return formatterName_; }

    // Совместимый API предыдущих работ.
    static void log(LogSource source, const std::string& message);
    static void log(LogLevel level, const std::string& source, const std::string& message);
    static void setEnabled(bool enabled);
    static std::size_t count(LogSource source);
    static std::size_t total();
    static const char* toString(LogSource source);
    static std::string fmt(double value, int precision = 1);
    static std::string lastError();

private:
    static void countEvent(const std::string& source);

    std::unique_ptr<ILogger> currentLogger_;
    std::unique_ptr<ILogFormatter> formatter_;
    std::string loggerName_ = "console";
    std::string formatterName_ = "text";

    static std::array<std::size_t, 4> counters_;
    static std::string lastError_;
};