#include "LoggingProxy.h"

#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "LogFormatters.h"
#include "Loggers.h"

std::array<std::size_t, 4> LoggingProxy::counters_{};
std::string LoggingProxy::lastError_;

LoggingProxy::LoggingProxy()
    : currentLogger_(std::make_unique<ConsoleLogger>()),
      formatter_(std::make_unique<TextFormatter>()) {
    currentLogger_->setFormatter(formatter_->clone());
}

LoggingProxy& LoggingProxy::global() {
    static LoggingProxy proxy;
    return proxy;
}

void LoggingProxy::log(const LogEvent& event) {
    if (!currentLogger_) throw std::logic_error("В LoggingProxy не выбран логгер");
    currentLogger_->log(event);
}

void LoggingProxy::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) throw std::invalid_argument("Форматтер не может быть пустым");
    auto targetCopy = formatter->clone();
    currentLogger_->setFormatter(std::move(targetCopy));
    formatter_ = std::move(formatter);
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (!logger) throw std::invalid_argument("Логгер не может быть пустым");
    // Настраиваем новый получатель до замены старого: при ошибке старый остаётся активным.
    logger->setFormatter(formatter_->clone());
    currentLogger_ = std::move(logger); // прежний FileLogger закрывает файл через RAII
}

bool LoggingProxy::setLoggerFromString(const std::string& type, const std::string& filename,
                                       std::string& error) {
    try {
        auto next = createLogger(type, filename);
        setLogger(std::move(next));
        loggerName_ = type;
        lastError_.clear();
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        lastError_ = error;
        return false;
    }
}

bool LoggingProxy::setFormatterFromString(const std::string& type, std::string& error) {
    try {
        auto next = createFormatter(type);
        setFormatter(std::move(next));
        formatterName_ = type;
        lastError_.clear();
        error.clear();
        return true;
    } catch (const std::exception& e) {
        error = e.what();
        lastError_ = error;
        return false;
    }
}

void LoggingProxy::countEvent(const std::string& source) {
    std::size_t index = counters_.size();
    if (source == "ENV") index = static_cast<std::size_t>(LogSource::ENV);
    else if (source == "OBJECT") index = static_cast<std::size_t>(LogSource::OBJECT);
    else if (source == "MODULE" || source.rfind("MODULE:", 0) == 0)
        index = static_cast<std::size_t>(LogSource::MODULE);
    else if (source == "CENTER" || source == "STATION" || source == "MEDIATOR")
        index = static_cast<std::size_t>(LogSource::CENTER);
    if (index < counters_.size()) ++counters_[index];
}

void LoggingProxy::log(LogSource source, const std::string& message) {
    const std::string category = source == LogSource::CENTER ? "STATION" : toString(source);
    log(LogLevel::INFO, category, message);
}

void LoggingProxy::log(LogLevel level, const std::string& source, const std::string& message) {
    countEvent(source);
    try {
        global().log(LogEvent{ level, source, message });
        lastError_.clear();
    } catch (const std::exception& e) {
        // Журнал не должен отменять уже выполненное предметное действие.
        lastError_ = e.what();
        std::cerr << "[LOGGER ERROR] " << lastError_ << '\n';
    } catch (...) {
        lastError_ = "Неизвестная ошибка логирования";
        std::cerr << "[LOGGER ERROR] " << lastError_ << '\n';
    }
}

void LoggingProxy::setEnabled(bool enabled) {
    std::string error;
    if (!global().setLoggerFromString(enabled ? "console" : "null", {}, error))
        lastError_ = std::move(error);
}

std::size_t LoggingProxy::count(LogSource source) {
    const auto index = static_cast<std::size_t>(source);
    return index < counters_.size() ? counters_[index] : 0;
}

std::size_t LoggingProxy::total() {
    std::size_t sum = 0;
    for (const auto value : counters_) sum += value;
    return sum;
}

const char* LoggingProxy::toString(LogSource source) {
    switch (source) {
    case LogSource::ENV: return "ENV";
    case LogSource::OBJECT: return "OBJECT";
    case LogSource::MODULE: return "MODULE";
    case LogSource::CENTER: return "CENTER";
    }
    return "?";
}

std::string LoggingProxy::fmt(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

std::string LoggingProxy::lastError() { return lastError_; }