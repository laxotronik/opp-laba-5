#pragma once
#include <string>
#include "CommandCenter.h"
#include "StationMemento.h"
class StationLoader {
public:
    StationMemento load(const std::string& filename) const;
    void restore(CommandCenter& station, const StationMemento& memento) const;
};
