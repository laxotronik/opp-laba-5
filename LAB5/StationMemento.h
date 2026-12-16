#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct ModuleData {
    int id = 0, kind = 0, positionIndex = 0, sector = 0, age = 0;
    std::string type, name;
    double health = 0, efficiency = 0, reserve = 0, researchPoints = 0;
    int researchTicks = 0;
    bool active = false, blocked = false;
};
struct ResourcesData { double energy=0, oxygen=0; int safetyLevel=0; };
struct StationStateData {
    std::size_t maxModules=0, currentModules=0;
    double totalDamage=0;
    int nextModuleId=1, turn=0;
    std::string environmentType, saveTimestamp;
};
struct ActiveEventData {
    std::string type;
    double strength=0;
    int remainingTime=0, affectedModuleIndex=-1;
};
struct EnvironmentData {
    std::string type;
    double hazardLevel=0, temperature=0, radiationLevel=0;
};

class StationMemento {
public:
    std::vector<ModuleData> modulesData;
    ResourcesData resourcesData;
    StationStateData stateData;
    std::vector<ActiveEventData> activeEventsData;
    EnvironmentData environmentData;
    int version=1;
    std::string checksum;
};
