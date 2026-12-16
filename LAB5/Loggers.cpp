#include "Loggers.h"

#include <stdexcept>
#include <utility>

#include "LogFormatters.h"

namespace {
    std::unique_ptr<ILogFormatter> defaultFormatter(std::unique_ptr<ILogFormatter> formatter) {
        return formatter ? std::move(formatter) : std::make_unique<TextFormatter>();
    }
}

ConsoleLogger::ConsoleLogger(std::unique_ptr<ILogFormatter> formatter)
    : formatter_(defaultFormatter(std::move(formatter))) {}

void ConsoleLogger::log(const LogEvent& event) {
    std::cout << formatter_->format(event) << '\n';
    if (!std::cout) throw std::runtime_error("Ошибка записи в консоль");
}

void ConsoleLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) throw std::invalid_argument("Форматтер не может быть пустым");
    formatter_ = std::move(formatter);
}

FileLogger::FileLogger(const std::string& filename, std::unique_ptr<ILogFormatter> formatter)
    : filename_(filename), file_(filename, std::ios::out | std::ios::app),
      formatter_(defaultFormatter(std::move(formatter))) {
    if (filename.empty()) throw std::invalid_argument("Для FileLogger нужно указать имя файла");
    if (!file_.is_open()) throw std::runtime_error("Не удалось открыть файл логов '" + filename + "'");
}

FileLogger::~FileLogger() {
    if (file_.is_open()) file_.close();
}

void FileLogger::log(const LogEvent& event) {
    file_ << formatter_->format(event) << '\n';
    file_.flush();
    if (!file_) throw std::runtime_error("Ошибка записи в файл логов '" + filename_ + "'");
}

void FileLogger::setFormatter(std::unique_ptr<ILogFormatter> formatter) {
    if (!formatter) throw std::invalid_argument("Форматтер не может быть пустым");
    formatter_ = std::move(formatter);
}

std::unique_ptr<ILogger> createLogger(const std::string& type, const std::string& filename) {
    if (type == "console") return std::make_unique<ConsoleLogger>();
    if (type == "file") return std::make_unique<FileLogger>(filename);
    if (type == "null") return std::make_unique<NullLogger>();
    throw std::invalid_argument("Неизвестный логгер '" + type + "'. Доступны: console, file, null");
}