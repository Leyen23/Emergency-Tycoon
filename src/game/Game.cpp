#include "game/Game.hpp"

#include <algorithm>
#include <array>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string priorityName(core::Priority priority) {
    switch (priority) {
    case core::Priority::High: return "ALTA";
    case core::Priority::Medium: return "media";
    case core::Priority::Low: return "baja";
    }
    return "desconocida";
}

std::string ageGroupName(core::Agegroup ageGroup) {
    switch (ageGroup) {
    case core::Agegroup::Child: return "niño/a";
    case core::Agegroup::Teen: return "adolescente";
    case core::Agegroup::Adult: return "adulto/a";
    case core::Agegroup::Older_adult: return "adulto/a mayor";
    }
    return "desconocido";
}

void printPatient(const simulation::PatientCase& patientCase) {
    const core::Patient& patient = patientCase.patient;
    std::cout << "  ID paciente: " << patient.getid() << " | "
              << patient.getname() << " ("
              << ageGroupName(patient.getAgeGroup()) << "), triaje "
              << priorityName(patientCase.getTriagePriority()) << " ["
              << core::toString(patientCase.getTriageColor()) << "], salud "
              << patientCase.health << "% | "
              << (patientCase.insured ? "asegurado" : "sin seguro");
    if (patientCase.waitingTurns > 0) {
        std::cout << ", espera " << patientCase.waitingTurns << " turno(s)";
    }
    std::cout << "\n    Esfuerzo estimado: "
              << simulation::requiredTreatmentEffort(patient)
              << " unidad(es) | Lesiones: ";
    for (std::size_t index = 0; index < patient.getInjuries().size(); ++index) {
        const core::Injury& injury = patient.getInjuries()[index];
        if (index > 0) std::cout << ", ";
        std::cout << core::toString(injury.gettypeinjury()) << " ("
                  << injury.getseverity() << "/3)";
    }
    std::cout << '\n';
}

void printStatus(const simulation::Simulation& simulation) {
    const core::Resources& resources = simulation.getResources();
    std::cout << "\n"
              << (simulation.isTurnPrepared() ? "Turno actual: día "
                                              : "Próximo turno: día ")
              << simulation.getDay() << ", turno "
              << simulation.getShift() << "/2\n"
              << "Fondos: $" << simulation.getFunds()
              << " | Reputación: " << simulation.getReputation() << "/100"
              << " | Cobertura estimada: "
              << simulation::Simulation::insuranceAdoptionPercent(
                     simulation.getReputation()) << "%"
              << " | Pacientes en espera: "
              << simulation.getWaitingPatients().size() << '\n';
    std::cout << "Subsidio estatal estimado al cierre del día: $"
              << simulation::Simulation::governmentGrantForReputation(
                     simulation.getReputation()) << '\n';
    std::cout << "Almacén: " << resources.getStorageUsed() << "/"
              << resources.getStorageCapacity() << " unidades\n";
    constexpr std::array<core::SupplyType, 9> supplyTypes = {
        core::SupplyType::Medicankit_Big,
        core::SupplyType::Medicalkit_little,
        core::SupplyType::Bandage,
        core::SupplyType::burn_kit,
        core::SupplyType::Bloodbag,
        core::SupplyType::Antibiotic,
        core::SupplyType::Paracetamol,
        core::SupplyType::oxygen,
        core::SupplyType::alcohol};
    for (const core::SupplyType supply : supplyTypes) {
        std::cout << "  " << core::toString(supply) << ": "
                  << resources.getsupply(supply) << " (costo $"
                  << simulation::Simulation::supplyPrice(supply) << "/u)\n";
    }
    std::cout << "Equipo rayos X: "
              << resources.getmachine(core::MachineType::Xray) << '\n';
    std::cout << "Personal:\n";
    for (const core::StaffMember& member : simulation.getStaff()) {
        std::cout << "  #" << member.getId() << ' '
                  << core::toString(member.getGrade()) << ' '
                  << core::toString(member.getRole()) << " nivel "
                  << member.getLevel() << '/' << member.getMaximumLevel()
                  << " (" << member.getExperience() << "/"
                  << member.getExperienceToNextLevel() << " XP), cansancio "
                  << member.getFatigue() << "% ("
                  << member.getWorkUnitsPerShift() << " unidades/turno), "
                  << (member.isOnDuty() ? "en este turno" : "descansando") << '\n';
    }
}

void printHelp() {
    std::cout << "\nComandos de planificación:\n"
              << "  t ID       poner paciente al principio de la cola manual\n"
              << "  r ID       rechazar paciente (pierdes reputación)\n"
              << "  b TIPO N   comprar insumos (usa 'help' para los tipos)\n"
              << "             big, basic, bandage, burn, blood, antibiotic,\n"
              << "             painkiller, oxygen, alcohol\n"
              << "  d ID       alternar si el empleado trabaja este turno\n"
              << "  hire d|n [junior|senior|expert] contratar personal\n"
              << "  up ID      mejorar al empleado (cuesta $180 x nivel)\n"
              << "  go         resolver el turno y ver el informe\n"
              << "  tutorial   volver a ver la explicación de mecánicas\n"
              << "  help       mostrar comandos; q salir\n";
}

void printTutorial() {
    std::cout << "\n=== TUTORIAL: EMERGENCY TYCOON ===\n"
              << "1. Cada día tiene dos turnos. Al empezar ves eventos, pacientes,\n"
              << "   lesiones, salud, prioridad por color y esfuerzo de atención.\n"
              << "   Amarillo = prioridad 1, naranja = 2, rojo = 3; negro = fallecido.\n"
              << "   Los incidentes especiales ocurren cerca de 1 de cada 10 días y\n"
              << "   reparten pacientes extra entre los dos turnos.\n"
              << "2. Puedes usar 't ID' para priorizar manualmente o dejar que el treap\n"
              << "   ordene los demás por prioridad, gravedad, espera e ID. 'r ID'\n"
              << "   rechaza al paciente y reduce la reputación.\n"
              << "3. Cada lesión consume insumos y unidades de trabajo. Un médico y un\n"
              << "   enfermero deben tener unidades disponibles para atender el caso.\n"
              << "   Más nivel aporta más unidades; el esfuerzo aparece en cada paciente.\n"
              << "4. El personal gana XP por trabajar y atender. 'd ID' alterna su turno:\n"
              << "   trabajar aumenta cansancio; descansar lo reduce. Evita sobrecargarlo.\n"
              << "   'hire d|n [junior|senior|expert]' contrata personal de distinto nivel.\n"
              << "5. 'b bandage 3' compra insumos; revisa precio y espacio del almacén.\n"
              << "   Las fracturas usan botiquín avanzado y rayos X (sangre si son\n"
              << "   graves); quemaduras usan kit y botiquín básico; cortes, venda y\n"
              << "   alcohol; fiebre, antibiótico y analgésico. Casos graves consumen\n"
              << "   oxígeno o más insumos. El almacén tiene 80 espacios. Los salarios\n"
              << "   se cobran cada turno.\n"
              << "   La reputación estima cuántos pacientes llegan asegurados; atenderlos\n"
              << "   genera un reembolso. El estado paga un subsidio al final del turno 2.\n"
              << "6. Los pacientes sin atención empeoran. Cuida fondos y reputación: si\n"
              << "   la reputación llega a cero, el hospital cierra.\n"
              << "Comandos completos: 'help'. Semilla para repetir una partida: ./out/emergency_tycoon 42\n"
              << "=================================\n";
}

bool parseSupply(const std::string& name, core::SupplyType& supply) {
    if (name == "big") supply = core::SupplyType::Medicankit_Big;
    else if (name == "basic") supply = core::SupplyType::Medicalkit_little;
    else if (name == "bandage") supply = core::SupplyType::Bandage;
    else if (name == "burn") supply = core::SupplyType::burn_kit;
    else if (name == "blood") supply = core::SupplyType::Bloodbag;
    else if (name == "antibiotic") supply = core::SupplyType::Antibiotic;
    else if (name == "painkiller") supply = core::SupplyType::Paracetamol;
    else if (name == "oxygen") supply = core::SupplyType::oxygen;
    else if (name == "alcohol") supply = core::SupplyType::alcohol;
    else return false;
    return true;
}

void printReport(const simulation::TurnReport& report,
                 const simulation::Simulation& simulation) {
    std::cout << "\n=== CIERRE DEL DÍA " << report.day << ", TURNO "
              << report.shift << "/2 ===\n"
              << simulation::toString(report.event.type) << ": "
              << report.event.description << '\n'
              << "Llegaron " << report.newArrivals << " paciente(s); atendidos: "
              << report.treatedPatientIds.size() << ", rechazados: "
              << report.rejectedPatientIds.size() << ", quedan esperando: "
              << report.waitingPatientIds.size() << ".\n";
    std::cout << "Atención: $" << report.treatmentIncome
              << " | Seguros: $" << report.insuranceIncome << " ("
              << report.insuredPatientsTreated << " paciente(s))"
              << " | Subsidio estatal: $" << report.stateGrant << '\n'
              << "Compras: $" << report.supplyExpenses
              << " | Salarios: $" << report.salaryExpenses
              << " | Insumos usados: " << report.suppliesUsed << " (valor $"
              << report.suppliesConsumedValue << ")\n";
    if (!report.lostPatientIds.empty()) {
        std::cout << "Pacientes perdidos por deterioro: ";
        for (const simulation::PatientCase& patientCase : report.lostPatients) {
            std::cout << "ID paciente " << patientCase.patient.getid() << " ["
                      << core::toString(patientCase.getTriageColor()) << "] ";
        }
        std::cout << "(impacto grave en reputación)\n";
    }
    if (!report.treatedPatientIds.empty()) {
        std::cout << "IDs atendidos: ";
        for (const int id : report.treatedPatientIds) std::cout << id << ' ';
        std::cout << "(usa 't ID' para priorizar)";
        std::cout << '\n';
    }
    if (!report.rejectedPatientIds.empty()) {
        std::cout << "IDs rechazados: ";
        for (const int id : report.rejectedPatientIds) std::cout << id << ' ';
        std::cout << '\n';
    }
    if (!report.waitingPatientIds.empty()) {
        std::cout << "IDs que siguen en espera: ";
        for (const int id : report.waitingPatientIds) std::cout << id << ' ';
        std::cout << '\n';
    }
    if (!report.leveledUpStaffIds.empty()) {
        std::cout << "¡Subieron de nivel! Personal: ";
        for (const int id : report.leveledUpStaffIds) std::cout << '#' << id << ' ';
        std::cout << '\n';
    }
    for (const std::string& failure : report.failedPurchases) {
        std::cout << "Compra no realizada: " << failure << '\n';
    }
    std::cout << "Ingresos: $" << report.income << " | Gastos del turno: $"
              << report.expenses << " | Fondos: $" << simulation.getFunds()
              << " | Reputación: " << report.reputation << "/100\n";
}

} // namespace

Game::Game(std::uint32_t seed) : simulation_(seed) {}

void Game::run() {
    std::cout << "Emergency Tycoon — simulador de gestión hospitalaria\n"
              << "Gestiona recursos, equipo y prioridades. Escribe 'help' para ver los comandos.\n";
    printTutorial();

    while (true) {
        printStatus(simulation_);
        const simulation::TurnPreview preview = simulation_.beginTurn();
        std::cout << "\n=== PLANIFICACIÓN DEL DÍA " << preview.day
                  << ", TURNO " << preview.shift << "/2 ===\n"
                  << simulation::toString(preview.event.type) << ": "
                  << preview.event.description << '\n'
                  << (preview.event.totalAdditionalPatients > 0
                          ? "Día especial: " +
                                std::to_string(preview.event.additionalPatients) +
                                " llegada(s) extra este turno; " +
                                std::to_string(preview.event.totalAdditionalPatients) +
                                " en el día completo.\n"
                          : std::string{})
                  << "Pacientes nuevos: " << preview.newArrivals << '\n';
        for (const simulation::PatientCase& patientCase : preview.patients) {
            printPatient(patientCase);
        }

        simulation::TurnPlan plan;
        std::string line;
        bool resolve = false;
        while (!resolve) {
            std::cout << "\n[día " << preview.day << ", turno "
                      << preview.shift << "]> ";
            if (!std::getline(std::cin, line)) return;
            std::istringstream commandLine(line);
            std::string command;
            commandLine >> command;

            if (command == "q" || command == "quit") {
                return;
            }
            if (command == "help") {
                printHelp();
                continue;
            }
            if (command == "tutorial") {
                printTutorial();
                continue;
            }
            if (command == "go") {
                resolve = true;
                continue;
            }
            if (command == "t" || command == "r") {
                int patientId = 0;
                if (!(commandLine >> patientId)) {
                    std::cout << "Indica un ID de paciente.\n";
                    continue;
                }
                const auto patientExists = std::find_if(
                    preview.patients.begin(), preview.patients.end(),
                    [patientId](const simulation::PatientCase& patientCase) {
                        return patientCase.patient.getid() == patientId;
                    });
                if (patientExists == preview.patients.end()) {
                    std::cout << "No hay un paciente en espera con ID "
                              << patientId << ". Revisa los ID visibles en la lista.\n";
                    continue;
                }
                auto& ids = command == "t" ? plan.treatmentOrder
                                            : plan.rejectedPatientIds;
                auto& oppositeIds = command == "t" ? plan.rejectedPatientIds
                                                    : plan.treatmentOrder;
                oppositeIds.erase(
                    std::remove(oppositeIds.begin(), oppositeIds.end(), patientId),
                    oppositeIds.end());
                if (std::find(ids.begin(), ids.end(), patientId) == ids.end()) {
                    ids.push_back(patientId);
                }
                std::cout << (command == "t" ? "Prioridad manual: ID paciente "
                                              : "Rechazo manual: ID paciente ")
                          << patientId << ".\n";
                continue;
            }
            if (command == "b") {
                std::string supplyName;
                int quantity = 0;
                core::SupplyType supply = core::SupplyType::Medicalkit_little;
                if (!(commandLine >> supplyName >> quantity) ||
                    !parseSupply(supplyName, supply) || quantity <= 0) {
                    std::cout << "Uso: b big|basic|bandage|burn|blood|antibiotic|painkiller|oxygen|alcohol cantidad\n";
                    continue;
                }
                plan.purchases.push_back({supply, quantity});
                std::cout << "Pedido agregado: " << quantity << " x "
                          << core::toString(supply) << " ($"
                          << simulation::Simulation::supplyPrice(supply) * quantity
                          << "). Se cobrará al cerrar el turno.\n";
                continue;
            }
            if (command == "d") {
                int staffId = 0;
                if (!(commandLine >> staffId)) {
                    std::cout << "Indica un ID de empleado.\n";
                } else {
                    const auto& staff = simulation_.getStaff();
                    const auto found = std::find_if(
                        staff.begin(), staff.end(), [staffId](const core::StaffMember& member) {
                            return member.getId() == staffId;
                        });
                    if (found == staff.end() ||
                        !simulation_.setStaffOnDuty(staffId, !found->isOnDuty())) {
                        std::cout << "No existe ese empleado.\n";
                    } else {
                        std::cout << "Disponibilidad actualizada.\n";
                        printStatus(simulation_);
                    }
                }
                continue;
            }
            if (command == "hire") {
                std::string role;
                std::string gradeName;
                commandLine >> role >> gradeName;
                if (role != "d" && role != "n") {
                    std::cout << "Uso: hire d|n [junior|senior|expert].\n";
                } else {
                    const core::StaffRole staffRole = role == "d"
                                                          ? core::StaffRole::Doctor
                                                          : core::StaffRole::Nurse;
                    core::StaffGrade grade = core::StaffGrade::Junior;
                    bool validGrade = true;
                    if (gradeName == "senior" || gradeName == "experienced") {
                        grade = core::StaffGrade::Experienced;
                    } else if (gradeName == "expert") {
                        grade = core::StaffGrade::Expert;
                    } else if (!gradeName.empty() && gradeName != "junior") {
                        validGrade = false;
                    }
                    if (!validGrade) {
                        std::cout << "Rango inválido. Usa junior, senior o expert.\n";
                    } else if (!simulation_.hireStaff(staffRole, grade)) {
                        std::cout << "Fondos insuficientes para contratar.\n";
                    } else {
                        std::cout << "Contratación de personal "
                                  << core::toString(grade) << " realizada por $"
                                  << simulation_.hireCost(staffRole, grade) << ".\n";
                        printStatus(simulation_);
                    }
                }
                continue;
            }
            if (command == "up") {
                int staffId = 0;
                if (!(commandLine >> staffId)) {
                    std::cout << "Uso: up ID.\n";
                } else {
                    const int cost = simulation_.upgradeCost(staffId);
                    if (cost == 0 || !simulation_.upgradeStaff(staffId)) {
                        std::cout << "No se pudo mejorar: revisa el ID, el nivel máximo y los fondos.\n";
                    } else {
                        std::cout << "Mejora realizada por $" << cost << ".\n";
                        printStatus(simulation_);
                    }
                }
                continue;
            }
            std::cout << "Comando desconocido. Escribe 'help'.\n";
        }

        printReport(simulation_.resolveTurn(plan), simulation_);
        if (simulation_.isGameOver()) {
            std::cout << "\nEl hospital cerró al perder toda su reputación. Fin de la partida.\n";
            return;
        }
    }
}
