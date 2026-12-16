#pragma once

#include "ILogFormatter.h"

class TextFormatter final : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    std::unique_ptr<ILogFormatter> clone() const override;
};

class JsonFormatter final : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    std::unique_ptr<ILogFormatter> clone() const override;
};

class CsvFormatter final : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
    std::unique_ptr<ILogFormatter> clone() const override;
};

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type);