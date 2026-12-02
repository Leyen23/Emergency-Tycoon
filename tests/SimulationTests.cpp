#include "core/Hash.hpp"
#include "core/Patient.hpp"
#include "core/Resources.hpp"
#include "simulation/DoctorBehaviorTree.hpp"
#include "simulation/Simulation.hpp"
#include "simulation/TriageHeap.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testHashTableSurvivesRehashOnIndexing() {
    core::HashTable<std::string, std::string> table(1, 0.5);
    table["first"] = "uno";
    table["second"] = "dos";
    table["third"] = "tres";

    require(table.size() == 3, "HashTable debe contar las entradas tras rehash");
    require(table.at("first") == "uno", "rehash debe conservar el primer valor");
    require(table.at("second") == "dos", "rehash debe conservar el segundo valor");
    require(table.at("third") == "tres", "operator[] debe devolver la entrada insertada");
}

void testHashTableCollisionUpdateEraseAndClear() {
    core::HashTable<std::string, std::string> table(1, 10000.0);
    for (int index = 0; index < 500; ++index) {
        const std::string key = "key-" + std::to_string(index);
        table.insert(key, "value-" + std::to_string(index));
    }
    require(table.size() == 500, "colisiones no deben perder entradas");
    for (int index = 0; index < 500; ++index) {
        const std::string key = "key-" + std::to_string(index);
        require(table.at(key) == "value-" + std::to_string(index),
                "cada valor debe sobrevivir a una cadena larga de colisiones");
    }

    table.insert("key-10", "actualizado");
    require(table.size() == 500 && table.at("key-10") == "actualizado",
            "insertar una clave repetida debe actualizar sin duplicar");
    table.erase("key-10");
    require(!table.contains("key-10") && table.size() == 499,
            "erase debe quitar solamente la clave seleccionada");
    bool missingEraseThrew = false;
    try {
        table.erase("not-present");
    } catch (const std::out_of_range&) {
        missingEraseThrew = true;
    }
    require(missingEraseThrew, "erase de clave ausente debe reportar el error esperado");
    table.clear();
    require(table.empty() && table.size() == 0,
            "clear debe resetear buckets y contador");

    core::HashTable<std::string, std::string> zeroBuckets(0, 0.0);
    zeroBuckets["safe"] = "fallback";
    require(zeroBuckets.at("safe") == "fallback",
            "una tabla creada con cero buckets debe normalizarse de forma segura");
}

void testSeedMakesPatientGenerationRepeatable() {
    core::PatientGenerator first(2026);
    core::PatientGenerator second(2026);
    const core::Patient firstPatient = first.generatePatient();
    const core::Patient secondPatient = second.generatePatient();

    require(firstPatient.getid() == secondPatient.getid(), "IDs deben ser repetibles por semilla");
    require(firstPatient.getname() == secondPatient.getname(), "nombres deben ser repetibles por semilla");
    require(firstPatient.getpriority() == secondPatient.getpriority(), "triaje debe ser repetible por semilla");
    require(firstPatient.getInjuries().size() == secondPatient.getInjuries().size(),
            "cantidad de lesiones debe ser repetible por semilla");
    for (std::size_t index = 0; index < firstPatient.getInjuries().size(); ++index) {
        require(firstPatient.getInjuries()[index].gettypeinjury() ==
                    secondPatient.getInjuries()[index].gettypeinjury(),
                "tipos de lesión deben ser repetibles por semilla");
        require(firstPatient.getInjuries()[index].getseverity() ==
                    secondPatient.getInjuries()[index].getseverity(),
                "severidad debe ser repetible por semilla");
    }
}

void testTurnLifecycleAndQueueAccounting() {
    simulation::Simulation hospital(42);
    bool rejectedResolve = false;
    try {
        hospital.resolveTurn();
    } catch (const std::logic_error&) {
        rejectedResolve = true;
    }
    require(rejectedResolve, "no se debe resolver un turno que no empezó");

    const simulation::TurnPreview preview = hospital.beginTurn();
    bool rejectedSecondBegin = false;
    try {
        hospital.beginTurn();
    } catch (const std::logic_error&) {
        rejectedSecondBegin = true;
    }
    require(rejectedSecondBegin, "no se debe abrir otro turno antes de resolverlo");

    const simulation::TurnReport report = hospital.resolveTurn();
    require(report.turn == 1, "el primer turno debe tener número 1");
    require(report.newArrivals == preview.newArrivals, "el informe debe reflejar las llegadas");
    int treatedWorkUnits = 0;
    for (const int treatedId : report.treatedPatientIds) {
        for (const simulation::PatientCase& patientCase : preview.patients) {
            if (patientCase.patient.getid() == treatedId) {
                treatedWorkUnits +=
                    simulation::requiredTreatmentEffort(patientCase.patient);
                break;
            }
        }
    }
    require(treatedWorkUnits <= 8,
            "el trabajo atendido no debe superar las unidades del personal inicial");
    require(report.treatedPatientIds.size() + report.waitingPatientIds.size() ==
                preview.patients.size() - report.lostPatientIds.size(),
            "cada paciente debe quedar atendido, perdido o en espera");
    require(!hospital.isTurnPrepared(), "el turno debe quedar cerrado tras resolverlo");
}

void testRejectionAndStaffProgression() {
    simulation::Simulation hospital(11);
    const simulation::TurnPreview preview = hospital.beginTurn();
    simulation::TurnPlan plan;
    const int rejectedId = preview.patients.front().patient.getid();
    plan.rejectedPatientIds.push_back(rejectedId);
    plan.treatmentOrder.push_back(rejectedId);
    const simulation::TurnReport report = hospital.resolveTurn(plan);

    require(report.rejectedPatientIds.size() == 1 &&
                report.rejectedPatientIds.front() == rejectedId,
            "la decisión manual de rechazo debe tener prioridad");
    require(report.reputation == 67, "rechazar un paciente debe afectar reputación");

    const int firstStaffId = hospital.getStaff().front().getId();
    require(hospital.upgradeCost(firstStaffId) == 180, "costo de mejora inicial esperado");
    require(hospital.upgradeStaff(firstStaffId), "debe permitir mejorar con fondos suficientes");
    require(hospital.getStaff().front().getLevel() == 2,
            "la mejora debe aumentar el nivel del empleado");
}

void testSeedRepeatsTheTurnAndEvent() {
    simulation::Simulation first(9876);
    simulation::Simulation second(9876);
    const simulation::TurnPreview firstPreview = first.beginTurn();
    const simulation::TurnPreview secondPreview = second.beginTurn();

    require(firstPreview.event.type == secondPreview.event.type,
            "el evento debe repetirse con la misma semilla");
    require(firstPreview.newArrivals == secondPreview.newArrivals,
            "el número de llegadas debe repetirse con la misma semilla");
    require(firstPreview.patients.size() == secondPreview.patients.size(),
            "el estado inicial de la cola debe ser repetible");
    for (std::size_t index = 0; index < firstPreview.patients.size(); ++index) {
        require(firstPreview.patients[index].patient.getname() ==
                    secondPreview.patients[index].patient.getname(),
                "las llegadas deben ser reproducibles");
        require(firstPreview.patients[index].insured ==
                    secondPreview.patients[index].insured,
                "la cobertura de seguro debe repetirse con la misma semilla");
    }
}

void testInsuranceAndGrantFormulasAreBounded() {
    require(simulation::Simulation::insuranceAdoptionPercent(-20) == 0,
            "la adopción no debe ser negativa");
    require(simulation::Simulation::insuranceAdoptionPercent(70) == 70,
            "la reputación debe traducirse al porcentaje de adopción");
    require(simulation::Simulation::insuranceAdoptionPercent(150) == 100,
            "la adopción no debe superar el 100 por ciento");
    require(simulation::Simulation::insuranceClaimPayment() == 45,
            "el reembolso por paciente asegurado debe ser explícito");
    require(simulation::Simulation::governmentGrantForReputation(-10) == 0,
            "la subvención no debe ser negativa");
    require(simulation::Simulation::governmentGrantForReputation(70) == 140,
            "la subvención diaria debe equivaler a dos dólares por punto");
    require(simulation::Simulation::governmentGrantForReputation(100) == 200,
            "la subvención debe respetar el máximo de reputación");
}

void testInsuranceClaimIsPaidOnlyForTreatedInsuredPatients() {
    bool foundAnInsuredTreatment = false;
    for (std::uint32_t seed = 0; seed < 300 && !foundAnInsuredTreatment; ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        const simulation::PatientCase* candidate = nullptr;
        for (const simulation::PatientCase& patientCase : preview.patients) {
            if (patientCase.insured &&
                simulation::requiredTreatmentEffort(patientCase.patient) <= 4) {
                candidate = &patientCase;
                break;
            }
        }
        if (candidate == nullptr) {
            continue;
        }

        simulation::TurnPlan plan;
        plan.treatmentOrder.push_back(candidate->patient.getid());
        const simulation::TurnReport report = hospital.resolveTurn(plan);
        if (std::find(report.treatedPatientIds.begin(), report.treatedPatientIds.end(),
                      candidate->patient.getid()) == report.treatedPatientIds.end()) {
            continue;
        }

        foundAnInsuredTreatment = true;
        require(report.insuredPatientsTreated >= 1,
                "el reporte debe contar pacientes asegurados atendidos");
        require(report.insuranceIncome ==
                    report.insuredPatientsTreated *
                        simulation::Simulation::insuranceClaimPayment(),
                "el reembolso debe corresponder solamente a asegurados atendidos");
        require(report.income == report.treatmentIncome + report.insuranceIncome,
                "en el primer turno no debe contarse subsidio estatal");
    }
    require(foundAnInsuredTreatment,
            "debe existir una semilla reproducible con un caso asegurado atendible");
}

void testUninsuredTreatmentDoesNotReceiveInsurancePayment() {
    bool foundAnUninsuredTreatment = false;
    for (std::uint32_t seed = 0; seed < 300 && !foundAnUninsuredTreatment; ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        const simulation::PatientCase* candidate = nullptr;
        simulation::TurnPlan plan;
        for (const simulation::PatientCase& patientCase : preview.patients) {
            if (!patientCase.insured &&
                simulation::requiredTreatmentEffort(patientCase.patient) <= 4) {
                candidate = &patientCase;
                plan.treatmentOrder.push_back(patientCase.patient.getid());
            } else {
                plan.rejectedPatientIds.push_back(patientCase.patient.getid());
            }
        }
        if (candidate == nullptr) {
            continue;
        }

        const simulation::TurnReport report = hospital.resolveTurn(plan);
        const int candidateId = candidate->patient.getid();
        if (std::find(report.treatedPatientIds.begin(), report.treatedPatientIds.end(),
                      candidateId) == report.treatedPatientIds.end()) {
            continue;
        }
        foundAnUninsuredTreatment = true;
        require(report.insuranceIncome == 0.0 &&
                    report.insuredPatientsTreated == 0,
                "atender un paciente sin cobertura no debe cobrar al seguro");
    }
    require(foundAnUninsuredTreatment,
            "debe existir una semilla con un caso sin seguro atendible");
}

void testRejectedInsuredPatientsDoNotGenerateClaims() {
    bool foundRejectedInsuredPatient = false;
    for (std::uint32_t seed = 0; seed < 300 && !foundRejectedInsuredPatient; ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        bool hasInsuredPatient = false;
        simulation::TurnPlan plan;
        for (const simulation::PatientCase& patientCase : preview.patients) {
            hasInsuredPatient = hasInsuredPatient || patientCase.insured;
            plan.rejectedPatientIds.push_back(patientCase.patient.getid());
        }
        if (!hasInsuredPatient) {
            continue;
        }

        const simulation::TurnReport report = hospital.resolveTurn(plan);
        foundRejectedInsuredPatient = true;
        require(report.treatedPatientIds.empty(),
                "los pacientes marcados para rechazo no deben recibir atención automática");
        require(report.insuranceIncome == 0.0 &&
                    report.insuredPatientsTreated == 0,
                "rechazar pacientes asegurados no debe generar reembolsos");
    }
    require(foundRejectedInsuredPatient,
            "las partidas de prueba deben generar algún paciente asegurado");
}

void testStateGrantOnlyArrivesAtEndOfSecondShift() {
    simulation::Simulation hospital(73);
    for (const core::StaffMember& member : hospital.getStaff()) {
        hospital.setStaffOnDuty(member.getId(), false);
    }

    hospital.beginTurn();
    const simulation::TurnReport firstShift = hospital.resolveTurn();
    require(firstShift.day == 1 && firstShift.shift == 1 &&
                firstShift.stateGrant == 0,
            "no se debe pagar el subsidio al cierre del primer turno");

    hospital.beginTurn();
    const simulation::TurnReport secondShift = hospital.resolveTurn();
    require(secondShift.day == 1 && secondShift.shift == 2,
            "el subsidio debe cerrarse al final del segundo turno");
    require(secondShift.stateGrant ==
                simulation::Simulation::governmentGrantForReputation(
                    secondShift.reputation),
            "la subvención debe calcularse con la reputación al cierre del día");
}

void testTurnFinancialLedgerBalances() {
    simulation::Simulation hospital(314);
    const double fundsBefore = hospital.getFunds();
    hospital.beginTurn();
    simulation::TurnPlan plan;
    plan.purchases.push_back({core::SupplyType::Bandage, 2});
    const simulation::TurnReport report = hospital.resolveTurn(plan);
    const double fundsAfter = hospital.getFunds();
    const double expectedFunds = fundsBefore + report.income - report.expenses;

    require(report.expenses == report.supplyExpenses + report.salaryExpenses,
            "el gasto total debe reconciliar compras y salarios");
    require(report.income == report.treatmentIncome + report.insuranceIncome +
                                  report.stateGrant,
            "el ingreso total debe reconciliar servicios, seguros y subvención");
    require(std::abs(fundsAfter - expectedFunds) < 0.001,
            "el libro financiero del turno debe cuadrar con los fondos");
}

void testSupplyWarehouseCapacityAndRemovalBoundaries() {
    core::Resources stock(100.0);
    require(stock.getStorageCapacity() == 80 && stock.getStorageUsed() == 0,
            "el almacén debe empezar vacío con capacidad conocida");
    require(stock.canStoreSupply(80) && !stock.canStoreSupply(81),
            "la validación debe respetar el límite físico del almacén");
    stock.addsupply(core::SupplyType::Bandage, 80);
    require(stock.getStorageUsed() == 80 && !stock.canStoreSupply(1),
            "llenar el almacén debe bloquear nuevas compras");

    bool overflowThrew = false;
    try {
        stock.addsupply(core::SupplyType::Antibiotic, 1);
    } catch (const std::invalid_argument&) {
        overflowThrew = true;
    }
    require(overflowThrew && stock.getsupply() == 80,
            "no se debe poder agregar inventario por encima de la capacidad");
    require(!stock.usesupply(core::SupplyType::Bandage, 81) &&
                stock.getsupply(core::SupplyType::Bandage) == 80,
            "consumir más unidades de las disponibles debe fallar sin mutar stock");
    require(!stock.usesupply(core::SupplyType::Bandage, -1),
            "una cantidad negativa no puede retirarse del inventario");
    require(stock.usesupply(core::SupplyType::Bandage, 1) &&
                stock.canStoreSupply(1),
            "consumir un insumo debe liberar espacio de almacén");
}

void testSupplyOrdersRespectStorageAndPrices() {
    simulation::Simulation hospital(555);
    const int initialStock = hospital.getResources().getStorageUsed();
    const int freeSpace = hospital.getResources().getStorageCapacity() - initialStock;
    const double fundsBefore = hospital.getFunds();
    hospital.beginTurn();
    simulation::TurnPlan plan;
    plan.purchases.push_back({core::SupplyType::alcohol, freeSpace});
    plan.purchases.push_back({core::SupplyType::Bandage, 1});
    const simulation::TurnReport report = hospital.resolveTurn(plan);

    require(report.failedPurchases.size() == 1,
            "pedido que rebasa el almacén debe ser rechazado");
    require(report.supplyExpenses ==
                freeSpace * simulation::Simulation::supplyPrice(core::SupplyType::alcohol),
            "el costo de compra debe calcularse por unidad y cantidad");
    require(std::abs(hospital.getFunds() -
                     (fundsBefore + report.income - report.expenses)) < 0.001,
            "compras, ingresos y salarios deben cuadrar con el saldo final");
}

void testSupplyPurchaseIsImmediateAndRespectsStorage() {
    simulation::Simulation hospital(556);
    const int initialBandages =
        hospital.getResources().getsupply(core::SupplyType::Bandage);
    const double initialFunds = hospital.getFunds();

    require(hospital.purchaseSupply(core::SupplyType::Bandage, 2),
            "la compra directa debe completarse con fondos y espacio");
    require(hospital.getResources().getsupply(core::SupplyType::Bandage) ==
                initialBandages + 2,
            "el producto debe aparecer inmediatamente en el almacén");
    require(hospital.getFunds() ==
                initialFunds -
                    2 * simulation::Simulation::supplyPrice(
                            core::SupplyType::Bandage),
            "la compra inmediata debe descontar el saldo al instante");

    const int freeSpace = hospital.getResources().getStorageCapacity() -
                          hospital.getResources().getStorageUsed();
    require(hospital.purchaseSupply(core::SupplyType::alcohol, freeSpace),
            "debe poder llenarse el espacio restante del almacén");
    const double fullWarehouseFunds = hospital.getFunds();
    require(!hospital.purchaseSupply(core::SupplyType::alcohol, 1) &&
                hospital.getFunds() == fullWarehouseFunds,
            "una compra sin espacio debe fallar sin cobrar");
    require(!hospital.purchaseSupply(core::SupplyType::Bandage, 0) &&
                hospital.getFunds() == fullWarehouseFunds,
            "una cantidad inválida no debe cobrar ni modificar el almacén");
    require(!hospital.purchaseSupply(static_cast<core::SupplyType>(99), 1) &&
                hospital.getFunds() == fullWarehouseFunds,
            "un tipo de producto inválido debe rechazarse con seguridad");
}

void testDayEndRejectsAllPatientsTheTeamCouldNotTreat() {
    simulation::Simulation hospital(557);
    for (const core::StaffMember& member : hospital.getStaff()) {
        require(hospital.setStaffOnDuty(member.getId(), false),
                "debe permitir desactivar al personal para probar rechazos");
    }
    const simulation::TurnPreview preview = hospital.beginTurn();
    simulation::TurnPlan plan;
    plan.rejectUnservedPatients = true;
    const simulation::TurnReport report = hospital.resolveTurn(plan);

    require(report.treatedPatientIds.empty(),
            "sin personal no deben marcarse pacientes como atendidos");
    require(report.rejectedPatientIds.size() == preview.patients.size(),
            "todo paciente sin atender debe contabilizarse como rechazado");
    require(report.waitingPatientIds.empty() &&
                hospital.getWaitingPatients().empty(),
            "el cierre del día no debe dejar pacientes en espera");
}

void testCriticalPatientCanDieBeforeDayEndRejection() {
    bool verifiedCriticalDeath = false;
    for (std::uint32_t seed = 0; seed < 500 && !verifiedCriticalDeath; ++seed) {
        simulation::Simulation hospital(seed);
        for (const core::StaffMember& member : hospital.getStaff()) {
            hospital.setStaffOnDuty(member.getId(), false);
        }

        const simulation::TurnPreview firstShift = hospital.beginTurn();
        std::vector<int> criticalPatientIds;
        for (const simulation::PatientCase& patient : firstShift.patients) {
            for (const core::Injury& injury : patient.patient.getInjuries()) {
                if (injury.getseverity() >= 3) {
                    criticalPatientIds.push_back(patient.patient.getid());
                    break;
                }
            }
        }
        if (criticalPatientIds.empty()) continue;
        hospital.resolveTurn();

        hospital.beginTurn();
        simulation::TurnPlan closeDay;
        closeDay.rejectUnservedPatients = true;
        const simulation::TurnReport finalShift = hospital.resolveTurn(closeDay);
        const bool criticalCaseDied = std::any_of(
            finalShift.lostPatientIds.begin(), finalShift.lostPatientIds.end(),
            [&criticalPatientIds](int id) {
                return std::find(criticalPatientIds.begin(),
                                 criticalPatientIds.end(), id) !=
                       criticalPatientIds.end();
            });
        if (criticalCaseDied) {
            verifiedCriticalDeath = true;
            require(finalShift.waitingPatientIds.empty() &&
                        hospital.getWaitingPatients().empty(),
                    "la defunción y el rechazo diario deben dejar la cola vacía");
        }
    }
    require(verifiedCriticalDeath,
            "un caso crítico sin atención durante dos turnos debe poder fallecer");
}

void testTreatmentRecipesCoverEveryInjuryType() {
    const auto requirementsFor = [](core::InjuryType type, int severity) {
        core::Patient patient(1, "Caso", core::Priority::High,
                             core::Personality::Neutral, core::Gender::Other, 30);
        patient.addInjury(core::Injury(type, severity));
        return simulation::getTreatmentRequirements(patient);
    };
    const auto quantity = [](const simulation::TreatmentRequirements& needs,
                             core::SupplyType supply) {
        return needs.supplies[static_cast<std::size_t>(supply)];
    };

    const auto fracture = requirementsFor(core::Fracture, 3);
    require(fracture.needsXray &&
                quantity(fracture, core::SupplyType::Medicankit_Big) == 1 &&
                quantity(fracture, core::SupplyType::Bloodbag) == 1,
            "fractura grave debe exigir rayos X, kit avanzado y sangre");

    const auto burn = requirementsFor(core::Burn, 3);
    require(quantity(burn, core::SupplyType::burn_kit) == 1 &&
                quantity(burn, core::SupplyType::Medicalkit_little) == 1 &&
                quantity(burn, core::SupplyType::oxygen) == 1 &&
                burn.needsRespirator,
            "quemadura grave exige kit, botiquín, oxígeno y respirador");

    const auto cut = requirementsFor(core::Cut, 2);
    require(quantity(cut, core::SupplyType::Bandage) == 1 &&
                quantity(cut, core::SupplyType::alcohol) == 1 &&
                quantity(cut, core::SupplyType::Medicalkit_little) == 1,
            "corte moderado debe consumir vendaje, alcohol y botiquín básico");

    const auto fever = requirementsFor(core::Fever, 3);
    require(quantity(fever, core::SupplyType::Antibiotic) == 1 &&
                quantity(fever, core::SupplyType::Paracetamol) == 1 &&
                quantity(fever, core::SupplyType::oxygen) == 1 &&
                fever.needsBloodAnalyzer,
            "fiebre grave exige medicación, oxígeno y analizador de sangre");
}

void testMixedTreatmentRecipesAggregateWithoutOverwriting() {
    core::Patient patient(2, "Mixto", core::Priority::High,
                          core::Personality::Neutral, core::Gender::Other, 40);
    patient.addInjury(core::Injury(core::Fracture, 3));
    patient.addInjury(core::Injury(core::Fever, 3));
    const simulation::TreatmentRequirements needs =
        simulation::getTreatmentRequirements(patient);
    require(needs.needsXray,
            "un paciente con fractura debe conservar el requisito de rayos X");
    require(needs.supplies[static_cast<std::size_t>(core::SupplyType::Medicankit_Big)] == 1 &&
                needs.supplies[static_cast<std::size_t>(core::SupplyType::Bloodbag)] == 1,
            "las necesidades de fractura deben mantenerse en pacientes con varias lesiones");
    require(needs.supplies[static_cast<std::size_t>(core::SupplyType::Antibiotic)] == 1 &&
                needs.supplies[static_cast<std::size_t>(core::SupplyType::Paracetamol)] == 1 &&
                needs.supplies[static_cast<std::size_t>(core::SupplyType::oxygen)] == 1,
            "las necesidades de fiebre deben acumularse con las de otras lesiones");

    core::Patient multipleCuts(3, "Cortes", core::Priority::High,
                               core::Personality::Neutral,
                               core::Gender::Other, 28);
    for (int injury = 0; injury < 3; ++injury) {
        multipleCuts.addInjury(core::Injury(core::Cut, 3));
    }
    const simulation::TreatmentRequirements capped =
        simulation::getTreatmentRequirements(multipleCuts);
    require(capped.supplies[static_cast<std::size_t>(core::SupplyType::Bandage)] == 1 &&
                capped.supplies[static_cast<std::size_t>(core::SupplyType::alcohol)] == 1 &&
                capped.supplies[static_cast<std::size_t>(core::SupplyType::Medicalkit_little)] == 1,
            "un mismo producto debe cubrir las lesiones compatibles de una visita");
}

void testTreatmentConsumesAndReportsExactlyItsRecipe() {
    bool verifiedTreatment = false;
    for (std::uint32_t seed = 0; seed < 300 && !verifiedTreatment; ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        const simulation::PatientCase* candidate = nullptr;
        simulation::TurnPlan plan;
        for (const simulation::PatientCase& patientCase : preview.patients) {
            if (candidate == nullptr &&
                simulation::requiredTreatmentEffort(patientCase.patient) <= 4) {
                candidate = &patientCase;
                plan.treatmentOrder.push_back(patientCase.patient.getid());
            } else {
                plan.rejectedPatientIds.push_back(patientCase.patient.getid());
            }
        }
        if (candidate == nullptr) continue;

        const simulation::TreatmentRequirements requirements =
            simulation::getTreatmentRequirements(candidate->patient);
        std::array<int, static_cast<std::size_t>(core::SupplyType::Count)> initialStock{};
        int expectedUnits = 0;
        double expectedValue = 0.0;
        for (std::size_t index = 0; index < initialStock.size(); ++index) {
            const auto supply = static_cast<core::SupplyType>(index);
            initialStock[index] = hospital.getResources().getsupply(supply);
            expectedUnits += requirements.supplies[index];
            expectedValue += requirements.supplies[index] *
                             simulation::Simulation::supplyPrice(supply);
        }

        const int patientId = candidate->patient.getid();
        const simulation::TurnReport report = hospital.resolveTurn(plan);
        if (std::find(report.treatedPatientIds.begin(), report.treatedPatientIds.end(),
                      patientId) == report.treatedPatientIds.end()) {
            continue;
        }
        verifiedTreatment = true;
        require(report.suppliesUsed == expectedUnits,
                "el informe debe contar exactamente los insumos de la receta");
        require(report.suppliesConsumedValue == expectedValue,
                "el informe debe valorar los insumos consumidos a precio unitario");
        for (std::size_t index = 0; index < initialStock.size(); ++index) {
            const auto supply = static_cast<core::SupplyType>(index);
            require(hospital.getResources().getsupply(supply) ==
                        initialStock[index] - requirements.supplies[index],
                    "el inventario debe descontar solamente la receta utilizada");
        }
    }
    require(verifiedTreatment,
            "debe encontrarse un paciente cuya receta inicial pueda atenderse");
}

void testEventsCreateTheirAssociatedInjuries() {
    std::array<bool, 8> seenTypes{};
    const auto expectedInjury = [](simulation::EventType type) {
        switch (type) {
        case simulation::EventType::TrafficAccident:
        case simulation::EventType::AttemptedMurder:
        case simulation::EventType::PoliceRaid: return core::Fracture;
        case simulation::EventType::UniversityFight:
        case simulation::EventType::DomesticDispute:
        case simulation::EventType::FootballHooligans: return core::Cut;
        case simulation::EventType::Epidemic: return core::Fever;
        case simulation::EventType::Routine: return core::Cut;
        }
        return core::Cut;
    };
    const auto verifyEventPatients = [&](const simulation::TurnPreview& preview) {
        const int extraCount = preview.event.additionalPatients;
        require(extraCount >= 0 &&
                    static_cast<std::size_t>(extraCount) <= preview.patients.size(),
                "cantidad de pacientes extra debe corresponder con la cola");
        if (extraCount == 0) return;
        const std::size_t firstEventPatient =
            preview.patients.size() - static_cast<std::size_t>(extraCount);
        for (std::size_t index = firstEventPatient;
             index < preview.patients.size(); ++index) {
            require(preview.patients[index].patient.getInjuries().front().gettypeinjury() ==
                        expectedInjury(preview.event.type),
                    "los pacientes extra deben corresponder con el evento");
        }
    };

    for (std::uint32_t seed = 0; seed < 3000 &&
                                  std::find(seenTypes.begin(), seenTypes.end(), false) !=
                                      seenTypes.end();
         ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        const std::size_t eventIndex =
            static_cast<std::size_t>(preview.event.type);
        seenTypes[eventIndex] = true;
        require(preview.event.totalAdditionalPatients >= 0 &&
                    preview.event.additionalPatients <=
                        preview.event.totalAdditionalPatients,
                "el evento debe separar las llegadas del turno y del día");
        if (preview.event.type == simulation::EventType::Routine) {
            require(preview.event.totalAdditionalPatients == 0,
                    "día habitual no debe agregar pacientes");
        } else {
            require(preview.event.totalAdditionalPatients >= 1 &&
                        preview.event.totalAdditionalPatients <= 3,
                    "el evento especial debe tener una afluencia limitada");
            require(preview.event.additionalPatients ==
                        (preview.event.totalAdditionalPatients + 1) / 2,
                    "las llegadas del evento deben dividirse entre los dos turnos");
            verifyEventPatients(preview);
        }

        hospital.resolveTurn();
        const simulation::TurnPreview secondShift = hospital.beginTurn();
        require(secondShift.day == 1 && secondShift.shift == 2,
                "el incidente debe continuar dentro del mismo día");
        require(secondShift.event.type == preview.event.type &&
                    secondShift.event.description == preview.event.description,
                "el mismo incidente debe persistir durante ambos turnos");
        require(preview.event.additionalPatients +
                    secondShift.event.additionalPatients ==
                    preview.event.totalAdditionalPatients,
                "la suma de llegadas especiales debe igualar el total diario");
        verifyEventPatients(secondShift);
    }
    require(std::find(seenTypes.begin(), seenTypes.end(), false) == seenTypes.end(),
            "las semillas de prueba deben cubrir todos los tipos de día");
}

void testSpecialEventsAreRareDays() {
    int specialDays = 0;
    constexpr int sampleDays = 1000;
    for (std::uint32_t seed = 0; seed < sampleDays; ++seed) {
        simulation::Simulation hospital(seed);
        const simulation::TurnPreview preview = hospital.beginTurn();
        if (preview.event.type != simulation::EventType::Routine) {
            ++specialDays;
        }
    }
    require(specialDays >= 60 && specialDays <= 140,
            "la frecuencia observada debe estar cerca del 10 por ciento diario");
}

void testWaitingPatientsDeteriorateAndCanBeLost() {
    simulation::Simulation hospital(42);
    for (const core::StaffMember& member : hospital.getStaff()) {
        require(hospital.setStaffOnDuty(member.getId(), false),
                "debe permitir dejar al personal fuera del turno");
    }

    bool patientWasLost = false;
    for (int turn = 0; turn < 12 && !patientWasLost; ++turn) {
        const simulation::TurnPreview preview = hospital.beginTurn();
        const simulation::TurnReport report = hospital.resolveTurn();
        if (!report.waitingPatientIds.empty()) {
            for (const simulation::PatientCase& patientCase : hospital.getWaitingPatients()) {
                require(patientCase.health < 100,
                        "pacientes sin atención deben perder salud");
            }
        }
        patientWasLost = !report.lostPatientIds.empty();
        require(report.lostPatients.size() == report.lostPatientIds.size(),
                "el informe debe conservar cada caso perdido para la interfaz");
        for (const simulation::PatientCase& lostPatient : report.lostPatients) {
            require(lostPatient.health == 0 &&
                        lostPatient.getTriageColor() == core::TriageColor::Black,
                    "los pacientes fallecidos deben mantener estado y color negro");
        }
        require(report.treatedPatientIds.size() + report.waitingPatientIds.size() +
                    report.lostPatientIds.size() == preview.patients.size(),
                "el deterioro debe mantener la contabilidad de casos");
    }
    require(patientWasLost, "la espera prolongada debe poder causar una pérdida");
}

void testStaffGrowthCapsCapacityAndFatigue() {
    core::StaffMember junior(1, core::StaffRole::Doctor);
    require(junior.getLevel() == 1 && junior.getMaximumLevel() == 3,
            "el personal junior debe empezar en nivel 1 y tener tope 3");
    require(junior.getWorkUnitsPerShift() == 4,
            "un empleado junior debe aportar cuatro unidades de trabajo");
    require(!junior.completeWorkShift(), "un turno no debe saltar niveles de inmediato");
    require(junior.getExperience() == 4 && junior.getFatigue() == 25,
            "trabajar debe dar experiencia y acumular cansancio");
    junior.completeWorkShift();
    require(junior.getFatigue() == 50, "dos turnos seguidos deben acumular fatiga");
    junior.addExperience(1000);
    require(junior.getLevel() == 3 && junior.isAtLevelCap(),
            "la experiencia no debe superar el límite junior");

    core::StaffMember senior(2, core::StaffRole::Nurse,
                             core::StaffGrade::Experienced);
    require(senior.getLevel() == 3 && senior.getMaximumLevel() == 5,
            "personal experimentado debe iniciar con mayor nivel y tope");
    require(senior.getWorkUnitsPerShift() == 6,
            "un empleado experimentado debe aportar más unidades de trabajo");
    senior.completeWorkShift();
    senior.completeWorkShift();
    require(senior.getEffectiveLevel() == 2 &&
                senior.getWorkUnitsPerShift() == 5,
            "la fatiga debe reducir temporalmente la capacidad efectiva");
    senior.restShift();
    require(senior.getFatigue() == 20 && senior.getWorkUnitsPerShift() == 6,
            "el descanso debe recuperar capacidad");

    core::StaffMember expert(3, core::StaffRole::Doctor, core::StaffGrade::Expert);
    require(expert.getLevel() == 5 && expert.getMaximumLevel() == 7 &&
                expert.getWorkUnitsPerShift() == 8,
            "personal experto debe iniciar con más unidades de trabajo");
    for (int shift = 0; shift < 10; ++shift) expert.completeWorkShift();
    require(expert.getFatigue() == 100,
            "el cansancio debe saturarse y no desbordar el rango permitido");
    for (int shift = 0; shift < 5; ++shift) expert.restShift();
    require(expert.getFatigue() == 0,
            "varios turnos de descanso deben recuperar totalmente el cansancio");
}

void testTwoShiftsPerDayAndRestScheduling() {
    simulation::Simulation hospital(73);
    const simulation::TurnPreview firstShift = hospital.beginTurn();
    require(firstShift.day == 1 && firstShift.shift == 1,
            "el primer turno debe ser el turno 1 del día 1");
    hospital.resolveTurn();
    require(hospital.getDay() == 1 && hospital.getShift() == 2,
            "después del primer turno debe ofrecerse el turno 2 del mismo día");
    const int firstStaffId = hospital.getStaff().front().getId();
    const int experienceAfterFirstShift = hospital.getStaff().front().getExperience();
    require(hospital.getStaff().front().getFatigue() == 25,
            "trabajar un turno debe aumentar el cansancio");

    const simulation::TurnPreview secondShift = hospital.beginTurn();
    require(secondShift.day == 1 && secondShift.shift == 2,
            "el segundo turno debe seguir siendo del mismo día");
    require(hospital.setStaffOnDuty(firstStaffId, false),
            "debe poder programarse el descanso del personal");
    hospital.resolveTurn();
    require(hospital.getStaff().front().getFatigue() == 0,
            "un turno de descanso debe reducir la fatiga acumulada");
    require(hospital.getStaff().front().getExperience() == experienceAfterFirstShift,
            "el descanso no debe sumar experiencia laboral");

    const simulation::TurnPreview nextDay = hospital.beginTurn();
    require(nextDay.day == 2 && nextDay.shift == 1,
            "cada dos turnos debe comenzar un nuevo día");
    hospital.resolveTurn();
}

void testSaveLoadPreservesTheSessionAndRandomSequence() {
    simulation::Simulation unfinished(8);
    unfinished.beginTurn();
    std::stringstream midTurnSave;
    require(!unfinished.save(midTurnSave),
            "no debe guardarse un turno que aún está en planificación");

    simulation::Simulation original(8080);
    original.beginTurn();
    simulation::TurnPlan plan;
    plan.purchases.push_back({core::SupplyType::Bandage, 2});
    original.resolveTurn(plan);

    std::stringstream saveFile;
    require(original.save(saveFile), "debe guardarse una partida entre turnos");
    simulation::Simulation restored(17);
    require(restored.load(saveFile), "debe cargarse una partida válida");
    require(restored.getTurn() == original.getTurn() &&
                restored.getDay() == original.getDay() &&
                restored.getShift() == original.getShift(),
            "la fecha y el turno deben persistir");
    require(restored.getFunds() == original.getFunds() &&
                restored.getReputation() == original.getReputation(),
            "fondos y reputación deben persistir");
    require(restored.getResources().getStorageUsed() ==
                original.getResources().getStorageUsed(),
            "el inventario debe persistir");
    require(restored.getWaitingPatients().size() ==
                original.getWaitingPatients().size(),
            "los pacientes en espera deben persistir");
    for (std::size_t index = 0; index < original.getWaitingPatients().size(); ++index) {
        const simulation::PatientCase& before = original.getWaitingPatients()[index];
        const simulation::PatientCase& after = restored.getWaitingPatients()[index];
        require(after.patient.getid() == before.patient.getid() &&
                    after.waitingTurns == before.waitingTurns &&
                    after.health == before.health && after.insured == before.insured &&
                    after.patient.getInjuries().size() ==
                        before.patient.getInjuries().size(),
                "ID, lesiones, espera, salud y seguro deben persistir");
    }
    require(restored.getStaff().size() == original.getStaff().size(),
            "el personal debe persistir");
    for (std::size_t index = 0; index < original.getStaff().size(); ++index) {
        const core::StaffMember& before = original.getStaff()[index];
        const core::StaffMember& after = restored.getStaff()[index];
        require(after.getId() == before.getId() &&
                    after.getLevel() == before.getLevel() &&
                    after.getExperience() == before.getExperience() &&
                    after.getFatigue() == before.getFatigue() &&
                    after.isOnDuty() == before.isOnDuty(),
                "nivel, XP, cansancio y disponibilidad deben persistir");
    }

    const simulation::TurnPreview originalNext = original.beginTurn();
    const simulation::TurnPreview restoredNext = restored.beginTurn();
    require(originalNext.event.type == restoredNext.event.type &&
                originalNext.event.additionalPatients ==
                    restoredNext.event.additionalPatients &&
                originalNext.newArrivals == restoredNext.newArrivals,
            "evento y llegadas futuras deben continuar la misma secuencia");
    require(originalNext.patients.size() == restoredNext.patients.size(),
            "la cola de pacientes debe reconstruirse");
    for (std::size_t index = 0; index < originalNext.patients.size(); ++index) {
        require(originalNext.patients[index].patient.getid() ==
                    restoredNext.patients[index].patient.getid() &&
                    originalNext.patients[index].patient.getname() ==
                        restoredNext.patients[index].patient.getname() &&
                    originalNext.patients[index].insured ==
                        restoredNext.patients[index].insured,
                "IDs, nombres y cobertura deben seguir deterministas tras cargar");
    }

    std::stringstream invalidSave("not a save file");
    const double fundsBeforeInvalidLoad = restored.getFunds();
    require(!restored.load(invalidSave) &&
                restored.getFunds() == fundsBeforeInvalidLoad,
            "un archivo inválido no debe mutar una sesión existente");
}

void testHiringExperiencedStaffImprovesCapacity() {
    simulation::Simulation hospital(8);
    require(hospital.hireStaff(core::StaffRole::Doctor,
                               core::StaffGrade::Experienced),
            "debe poder contratar personal experimentado");
    const core::StaffMember& newDoctor = hospital.getStaff().back();
    require(newDoctor.getGrade() == core::StaffGrade::Experienced &&
                newDoctor.getLevel() == 3 && newDoctor.getWorkUnitsPerShift() == 6,
            "la contratación de mejor rango debe aumentar la capacidad disponible");
    require(hospital.getFunds() == 500.0,
            "contratar personal experimentado debe aplicar su costo");
}

void testComplexCasesRequireMoreTreatmentEffort() {
    core::Patient mild(1, "A", core::Priority::Low, core::Personality::Neutral,
                       core::Gender::Other, 30);
    mild.addInjury(core::Injury(core::Cut, 1));
    core::Patient severe(2, "B", core::Priority::High,
                         core::Personality::Neutral, core::Gender::Other, 30);
    severe.addInjury(core::Injury(core::Fracture, 3));
    core::Patient complex(3, "C", core::Priority::High,
                          core::Personality::Neutral, core::Gender::Other, 30);
    complex.addInjury(core::Injury(core::Fracture, 3));
    complex.addInjury(core::Injury(core::Burn, 2));
    complex.addInjury(core::Injury(core::Cut, 1));

    require(simulation::requiredTreatmentEffort(mild) == 1,
            "una lesión leve debe requerir poco tiempo");
    require(simulation::requiredTreatmentEffort(severe) == 3,
            "una lesión grave debe requerir más esfuerzo");
    require(simulation::requiredTreatmentEffort(complex) == 5,
            "los casos con varias lesiones deben ser más costosos de atender");
}

void testTriageHeapMatchesReferenceOrderingAtScale() {
    simulation::TriageHeap triage;
    std::mt19937 random(773);
    std::uniform_int_distribution<int> priorityDistribution(1, 3);
    std::uniform_int_distribution<int> severityDistribution(1, 3);
    std::uniform_int_distribution<int> waitDistribution(0, 20);
    std::uniform_int_distribution<int> ageUrgencyDistribution(0, 1);
    std::vector<simulation::TriageKey> expected;
    expected.reserve(1500);

    for (int patientId = 1; patientId <= 1500; ++patientId) {
        simulation::TriageKey key{priorityDistribution(random),
                                  severityDistribution(random),
                                  waitDistribution(random), patientId,
                                  ageUrgencyDistribution(random)};
        require(triage.insert(key), "el heap debe aceptar cada ID único");
        expected.push_back(key);
    }
    std::sort(expected.begin(), expected.end(),
              [](const simulation::TriageKey& lhs,
                 const simulation::TriageKey& rhs) {
                  if (lhs.priority != rhs.priority)
                      return lhs.priority > rhs.priority;
                   if (lhs.severity != rhs.severity)
                       return lhs.severity > rhs.severity;
                   if (lhs.ageUrgency != rhs.ageUrgency)
                       return lhs.ageUrgency > rhs.ageUrgency;
                   if (lhs.waitingTurns != rhs.waitingTurns)
                      return lhs.waitingTurns > rhs.waitingTurns;
                  return lhs.patientId < rhs.patientId;
              });

    for (const simulation::TriageKey& key : expected) {
        require(!triage.empty(), "el heap no debe perder pacientes durante el drenaje");
        require(triage.popMostUrgent() == key.patientId,
                "el orden del heap debe coincidir con el comparador de referencia");
    }
    require(triage.empty() && triage.size() == 0,
            "el drenaje completo debe dejar el heap vacío");
    bool emptyPopThrew = false;
    try {
        triage.popMostUrgent();
    } catch (const std::out_of_range&) {
        emptyPopThrew = true;
    }
    require(emptyPopThrew, "extraer de un heap vacío debe producir error controlado");

    triage.insert({2, 2, 0, 2000});
    triage.clear();
    require(triage.empty(), "clear debe vaciar y resetear el tamaño");
}

void testTriageColorsMatchPriorityAndDeath() {
    require(core::triageColorForPriority(core::Priority::Low) ==
                core::TriageColor::Yellow,
            "prioridad 1 debe ser amarilla");
    require(core::triageColorForPriority(core::Priority::Medium) ==
                core::TriageColor::Orange,
            "prioridad 2 debe ser naranja");
    require(core::triageColorForPriority(core::Priority::High) ==
                core::TriageColor::Red,
            "prioridad 3 debe ser roja");

    core::Patient patient(77, "Paciente", core::Priority::Low,
                          core::Personality::Neutral, core::Gender::Other, 30);
    simulation::PatientCase patientCase{patient, 4, 0};
    require(patientCase.getTriageColor() == core::TriageColor::Black,
            "un paciente fallecido debe mostrarse negro");

    patientCase.health = 100;
    patientCase.waitingTurns = 2;
    require(patientCase.getTriageColor() == core::TriageColor::Orange,
            "el color debe reflejar la prioridad actual tras la espera");
    patientCase.waitingTurns = 4;
    require(patientCase.getTriageColor() == core::TriageColor::Red,
            "la prioridad debe seguir escalando si el paciente espera");
}

void testTriageHeapUsesInjuryAgeAndWait() {
    simulation::TriageHeap heap;
    require(heap.insert({3, 3, 3, 1, 0}), "debe insertar caso grave adulto");
    require(heap.insert({3, 3, 0, 2, 1}), "debe insertar caso grave vulnerable");
    require(heap.insert({3, 3, 5, 3, 0}), "debe insertar caso grave con espera");
    require(heap.insert({3, 2, 10, 4, 1}), "debe insertar lesión menos grave");
    require(heap.insert({2, 3, 10, 5, 1}), "debe insertar prioridad inferior");
    require(!heap.insert({3, 3, 0, 2, 1}), "no debe duplicar el ID del paciente");

    require(heap.popMostUrgent() == 2,
            "entre lesiones iguales la edad vulnerable prevalece sobre la espera");
    require(heap.popMostUrgent() == 3,
            "la espera desempatan pacientes con la misma urgencia y edad");
    require(heap.popMostUrgent() == 1,
            "las lesiones más graves preceden a las menos graves");
    require(heap.popMostUrgent() == 4,
            "la gravedad de lesión precede a la prioridad inferior");
    require(heap.popMostUrgent() == 5,
            "la prioridad de triaje permanece como criterio principal");
    require(heap.empty(), "el heap debe vaciarse al atender todos los casos");
}

void testDoctorBehaviorTreeAndMachineUpgrades() {
    core::Patient patient(801, "Caso", core::Priority::Medium,
                         core::Personality::Neutral, core::Gender::Other, 42);
    simulation::PatientCase patientCase{patient, 0, 100, false};
    const simulation::DoctorBehaviorTree behavior;
    require(behavior.shouldTreat(patientCase, true, true, true),
            "el árbol deja pasar un caso con personal e insumos disponibles");
    const simulation::DoctorAssessment initialAssessment =
        behavior.assess(patientCase, true, true, true);
    patientCase.waitingTurns = 2;
    const simulation::DoctorAssessment delayedAssessment =
        behavior.assess(patientCase, true, true, true);
    require(delayedAssessment.urgencyScore > initialAssessment.urgencyScore &&
                delayedAssessment.thought.find("URGENTE") != std::string::npos,
            "el pensamiento debe elevar la urgencia al crecer la espera");
    patientCase.waitingTurns = 0;
    require(!behavior.shouldTreat(patientCase, false, true, true),
            "el árbol espera si no hay doctor disponible");
    require(!behavior.shouldTreat(patientCase, true, false, true),
            "el árbol espera si no hay apoyo de enfermería");
    require(!behavior.shouldTreat(patientCase, true, true, false),
            "el árbol espera si faltan insumos o equipo");
    patientCase.health = 0;
    require(!behavior.shouldTreat(patientCase, true, true, true),
            "el árbol no intenta atender a un paciente fallecido");

    simulation::Simulation hospital(414);
    core::Patient fracture(802, "Fractura", core::Priority::High,
                           core::Personality::Neutral, core::Gender::Other, 34);
    fracture.addInjury(core::Injury(core::Fracture, 3));
    const simulation::PatientCase severeFracture{fracture, 1, 72, false};
    const simulation::DoctorAssessment bloodAssessment =
        behavior.assess(severeFracture, true, true, true);
    const simulation::DoctorAssessment missingBloodAssessment =
        behavior.assess(severeFracture, true, true, false);
    require(bloodAssessment.needsBlood &&
                bloodAssessment.thought.find("SANGRE LISTA") != std::string::npos,
            "el árbol debe señalar sangre necesaria y disponible");
    require(!missingBloodAssessment.canTreat &&
                missingBloodAssessment.thought.find("sangre") != std::string::npos,
            "el árbol debe explicar la espera por falta de sangre");
    require(hospital.machineUpgradeCost(core::MachineType::Xray) == 700,
            "la primera mejora de rayos X debe escalar desde el equipo inicial");
    require(hospital.effectiveTreatmentEffort(fracture) == 3,
            "el equipo inicial establece el esfuerzo base de una fractura");
    require(hospital.upgradeMachine(core::MachineType::Xray),
            "debe poder comprarse una mejora con fondos suficientes");
    require(hospital.getResources().getmachine(core::MachineType::Xray) == 2,
            "la compra debe aumentar el nivel del equipo");
    require(hospital.effectiveTreatmentEffort(fracture) == 2,
            "mejorar rayos X reduce el esfuerzo de atender fracturas");
    require(hospital.machineUpgradeCost(core::MachineType::Xray) == 1050,
            "la siguiente mejora debe costar más que la anterior");
    require(!hospital.upgradeMachine(core::MachineType::Xray),
            "no debe permitir mejoras sin fondos suficientes");
}

} // namespace

int main() {
    struct TestCase {
        const char* name;
        void (*run)();
    };
    const TestCase tests[] = {
        {"HashTable conserva valores al rehashear", testHashTableSurvivesRehashOnIndexing},
        {"HashTable maneja colisiones, actualizaciones y borrado", testHashTableCollisionUpdateEraseAndClear},
        {"Generador de pacientes es repetible por semilla", testSeedMakesPatientGenerationRepeatable},
        {"Ciclo de turno y contabilidad de pacientes", testTurnLifecycleAndQueueAccounting},
        {"Rechazo manual y mejora del personal", testRejectionAndStaffProgression},
        {"Partida y cobertura son repetibles por semilla", testSeedRepeatsTheTurnAndEvent},
        {"Fórmulas de seguros y subsidio tienen límites", testInsuranceAndGrantFormulasAreBounded},
        {"Aseguradora reembolsa solo casos atendidos", testInsuranceClaimIsPaidOnlyForTreatedInsuredPatients},
        {"Paciente sin seguro no genera reembolso", testUninsuredTreatmentDoesNotReceiveInsurancePayment},
        {"Rechazo de asegurados no genera reclamos", testRejectedInsuredPatientsDoNotGenerateClaims},
        {"Subsidio se paga al final del segundo turno", testStateGrantOnlyArrivesAtEndOfSecondShift},
        {"Libro de ingresos y gastos cuadra", testTurnFinancialLedgerBalances},
        {"Almacén limita stock y protege los límites de inventario", testSupplyWarehouseCapacityAndRemovalBoundaries},
        {"Pedidos aplican precios y respetan el espacio", testSupplyOrdersRespectStorageAndPrices},
        {"Compra directa añade al almacén al instante", testSupplyPurchaseIsImmediateAndRespectsStorage},
        {"Cierre diario rechaza los pacientes no atendidos", testDayEndRejectsAllPatientsTheTeamCouldNotTreat},
        {"Caso crítico puede fallecer antes del rechazo diario", testCriticalPatientCanDieBeforeDayEndRejection},
        {"Cada tipo de lesión tiene una receta de insumos", testTreatmentRecipesCoverEveryInjuryType},
        {"Recetas de múltiples lesiones acumulan insumos", testMixedTreatmentRecipesAggregateWithoutOverwriting},
        {"Atención descuenta y valora exactamente los insumos usados", testTreatmentConsumesAndReportsExactlyItsRecipe},
        {"Eventos especiales persisten y reparten llegadas por día", testEventsCreateTheirAssociatedInjuries},
        {"Los días especiales aparecen cerca del 10 por ciento", testSpecialEventsAreRareDays},
        {"Pacientes en espera empeoran y se conservan al fallecer", testWaitingPatientsDeteriorateAndCanBeLost},
        {"Experiencia, límites de nivel y fatiga", testStaffGrowthCapsCapacityAndFatigue},
        {"Dos turnos diarios y programación del descanso", testTwoShiftsPerDayAndRestScheduling},
        {"Guardado y continuación conservan la partida", testSaveLoadPreservesTheSessionAndRandomSequence},
        {"Contratar personal experimentado aumenta unidades", testHiringExperiencedStaffImprovesCapacity},
        {"Casos complejos requieren más esfuerzo", testComplexCasesRequireMoreTreatmentEffort},
        {"Heap coincide con orden de referencia en 1500 casos", testTriageHeapMatchesReferenceOrderingAtScale},
        {"Heap de triaje prioriza lesión, edad y espera", testTriageHeapUsesInjuryAgeAndWait},
        {"Árbol de conducta y mejoras de equipo", testDoctorBehaviorTreeAndMachineUpgrades},
        {"Colores de triaje y fallecimiento", testTriageColorsMatchPriorityAndDeath},
    };

    int passed = 0;
    int failed = 0;
    for (const TestCase& test : tests) {
        try {
            test.run();
            ++passed;
            std::cout << "[PASS] " << test.name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cout << "[FAIL] " << test.name << " — " << error.what() << '\n';
        } catch (...) {
            ++failed;
            std::cout << "[FAIL] " << test.name << " — error desconocido\n";
        }
    }
    std::cout << "\nResultado: " << passed << " aprobadas, " << failed
              << " fallidas, " << passed + failed << " en total.\n";
    return failed == 0 ? 0 : 1;
}
