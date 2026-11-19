#pragma once

#include <string>

namespace simulation {

enum class EventType {
    Routine,
    TrafficAccident,
    UniversityFight,
    DomesticDispute,
    AttemptedMurder,
    PoliceRaid,
    FootballHooligans,
    Epidemic
};

struct Event {
    EventType type = EventType::Routine;
    // Additional arrivals assigned to the current shift and the whole day.
    int additionalPatients = 0;
    int totalAdditionalPatients = 0;
    std::string description;
};

std::string toString(EventType type);

} // namespace simulation
