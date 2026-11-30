#pragma once

#include <string>

namespace simulation {

struct PatientCase;

struct DoctorAssessment {
    bool canTreat = false;
    bool needsBlood = false;
    int urgencyScore = 0;
    std::string thought;
};

// A small sequence behavior tree used by the autonomous doctor workflow.
// Every condition must pass before the doctor attempts the treatment action.
class DoctorBehaviorTree {
public:
    DoctorAssessment assess(const PatientCase& patient, bool doctorAvailable,
                            bool nurseAvailable,
                            bool suppliesAvailable) const;
    bool shouldTreat(const PatientCase& patient, bool doctorAvailable,
                     bool nurseAvailable, bool suppliesAvailable) const;
};

} // namespace simulation
