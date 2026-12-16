#include "LogFormatters.h"

#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
    std::string displayTimestamp(const std::string& timestamp) {
        std::string result = timestamp;
        if (result.size() > 10 && result[10] == 'T') result[10] = ' ';
        return result;
    }

    std::string jsonEscape(const std::string& value) {
        std::ostringstream out;
        for (unsigned char c : value) {
            switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(c) << std::dec << std::setfill(' ');
                } else {
                    out << static_cast<char>(c);
                }
            }
        }
        return out.str();
    }

    std::string csvEscape(const std::string& value) {
        const bool quote = value.find_first_of(";\"\r\n") != std::string::npos;
        if (!quote) return value;
        std::string escaped;
        escaped.reserve(value.size() + 2);
        escaped.push_back('"');
        for (char c : value) {
            if (c == '"') escaped.push_back('"');
            escaped.push_back(c);
        }
        escaped.push_back('"');
        return escaped;
    }
}

std::string TextFormatter::format(const LogEvent& event) const {
    return "[" + displayTimestamp(event.timestamp) + "] [" + toString(event.level) +
        "] [" + event.source + "] " + event.message;
}

std::unique_ptr<ILogFormatter> TextFormatter::clone() const {
    return std::make_unique<TextFormatter>(*this);
}

std::string JsonFormatter::format(const LogEvent& event) const {
    return "{\"timestamp\":\"" + jsonEscape(event.timestamp) + "\",\"level\":\"" +
        jsonEscape(toString(event.level)) + "\",\"source\":\"" + jsonEscape(event.source) +
        "\",\"message\":\"" + jsonEscape(event.message) + "\"}";
}

std::unique_ptr<ILogFormatter> JsonFormatter::clone() const {
    return std::make_unique<JsonFormatter>(*this);
}

std::string CsvFormatter::format(const LogEvent& event) const {
    return csvEscape(displayTimestamp(event.timestamp)) + ";" + csvEscape(toString(event.level)) +
        ";" + csvEscape(event.source) + ";" + csvEscape(event.message);
}

std::unique_ptr<ILogFormatter> CsvFormatter::clone() const {
    return std::make_unique<CsvFormatter>(*this);
}

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type) {
    if (type == "text") return std::make_unique<TextFormatter>();
    if (type == "json") return std::make_unique<JsonFormatter>();
    if (type == "csv") return std::make_unique<CsvFormatter>();
    throw std::invalid_argument("Неизвестный формат логирования '" + type + "'. Доступны: text, json, csv");
}