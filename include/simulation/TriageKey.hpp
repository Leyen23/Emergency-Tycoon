#pragma once

namespace simulation {

struct TriageKey {
    int priority;
    int severity;
    int waitingTurns;
    int patientId;
    int ageUrgency = 0;
};

} // namespace simulation
