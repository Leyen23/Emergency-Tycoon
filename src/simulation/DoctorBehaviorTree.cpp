#include "simulation/DoctorBehaviorTree.hpp"

#include "simulation/Simulation.hpp"

#include <array>
#include <functional>

namespace simulation {

bool DoctorBehaviorTree::shouldTreat(const PatientCase& patient,
                                     bool doctorAvailable,
                                     bool nurseAvailable,
                                     bool suppliesAvailable) const {
    using Condition = std::function<bool()>;
    const std::array<Condition, 4> treatmentSequence = {
        [&patient] { return patient.health > 0; },
        [doctorAvailable] { return doctorAvailable; },
        [nurseAvailable] { return nurseAvailable; },
        [suppliesAvailable] { return suppliesAvailable; }};

    for (const Condition& condition : treatmentSequence) {
        if (!condition()) {
            return false;
        }
    }
    return true;
}

} // namespace simulation
