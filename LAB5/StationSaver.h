#pragma once
#include <string>
#include "CommandCenter.h"
#include "StationMemento.h"
class StationSaver {
public:
    void save(const CommandCenter& station, const std::string& filename) const;
};
