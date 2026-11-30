#include "simulation/DoctorBehaviorTree.hpp"

#include "simulation/Simulation.hpp"

#include <algorithm>
#include <sstream>

namespace simulation {

DoctorAssessment DoctorBehaviorTree::assess(const PatientCase& patient,
                                             bool doctorAvailable,
                                             bool nurseAvailable,
                                             bool suppliesAvailable) const {
    DoctorAssessment assessment;
    int maximumSeverity = 0;
    for (const core::Injury& injury : patient.patient.getInjuries()) {
        maximumSeverity = std::max(maximumSeverity, injury.getseverity());
        if (injury.getseverity() >= 3 &&
            injury.gettypeinjury() == core::Fracture) {
            assessment.needsBlood = true;
        }
    }
    const int priority = static_cast<int>(patient.getTriagePriority());
    const bool vulnerable = patient.patient.getage() < 13 ||
                            patient.patient.getage() >= 65;
    assessment.urgencyScore =
        priority * 20 + maximumSeverity * 12 + patient.waitingTurns * 8 +
        (100 - std::clamp(patient.health, 0, 100)) / 4 +
        (vulnerable ? 12 : 0);

    std::string priorityLabel = priority >= 3 ? "URGENTE"
                                : priority == 2 ? "MEDIA"
                                                : "BAJA";
    std::ostringstream thought;
    if (patient.health <= 0) {
        thought << "MORGUE: paciente sin signos vitales";
        assessment.thought = thought.str();
        return assessment;
    }
    if (!suppliesAvailable) {
        thought << "ESPERA: ";
        if (assessment.needsBlood) thought << "requiere sangre/equipo";
        else thought << "faltan insumos o equipo";
        assessment.thought = thought.str();
        return assessment;
    }
    if (!doctorAvailable) {
        assessment.thought = "ESPERA: medicos ocupados o fatigados";
        return assessment;
    }
    if (!nurseAvailable) {
        assessment.thought = "ESPERA: falta apoyo de enfermeria";
        return assessment;
    }

    assessment.canTreat = true;
    thought << "ATENDER " << priorityLabel << " P" << assessment.urgencyScore;
    if (assessment.needsBlood) thought << " SANGRE LISTA";
    if (vulnerable) thought << " VULNERABLE";
    assessment.thought = thought.str();
    return assessment;
}

bool DoctorBehaviorTree::shouldTreat(const PatientCase& patient,
                                     bool doctorAvailable,
                                     bool nurseAvailable,
                                     bool suppliesAvailable) const {
    return assess(patient, doctorAvailable, nurseAvailable, suppliesAvailable)
        .canTreat;
}

} // namespace simulation
