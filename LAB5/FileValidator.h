#pragma once
#include <string>
class FileValidator {
public:
    static bool validate(const std::string& filename, std::string* error = nullptr);
};
