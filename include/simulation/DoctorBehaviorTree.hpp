#pragma once

namespace simulation {

struct PatientCase;

// A small sequence behavior tree used by the autonomous doctor workflow.
// Every condition must pass before the doctor attempts the treatment action.
class DoctorBehaviorTree {
public:
    bool shouldTreat(const PatientCase& patient, bool doctorAvailable,
                     bool nurseAvailable, bool suppliesAvailable) const;
};

} // namespace simulation
