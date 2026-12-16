#pragma once

#include <memory>
#include <string>

#include "LogEvent.h"

class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;
    virtual std::string format(const LogEvent& event) const = 0;
    virtual std::unique_ptr<ILogFormatter> clone() const = 0;
};