#pragma once

#include <fstream>
#include <iostream>
#include <memory>
#include <string>

#include "ILogger.h"

class ConsoleLogger final : public ILogger {
public:
    explicit ConsoleLogger(std::unique_ptr<ILogFormatter> formatter = {});
    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;

private:
    std::unique_ptr<ILogFormatter> formatter_;
};

class FileLogger final : public ILogger {
public:
    explicit FileLogger(const std::string& filename, std::unique_ptr<ILogFormatter> formatter = {});
    ~FileLogger() override;

    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;
    FileLogger(FileLogger&&) = delete;
    FileLogger& operator=(FileLogger&&) = delete;

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    const std::string& filename() const { return filename_; }

private:
    std::string filename_;
    std::ofstream file_;        // RAII: закрывается при уничтожении FileLogger
    std::unique_ptr<ILogFormatter> formatter_;
};

class NullLogger final : public ILogger {
public:
    void log(const LogEvent&) override {}
    void setFormatter(std::unique_ptr<ILogFormatter>) override {}
};

std::unique_ptr<ILogger> createLogger(const std::string& type, const std::string& filename = {});