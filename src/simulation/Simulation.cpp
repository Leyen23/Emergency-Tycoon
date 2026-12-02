#include "simulation/Simulation.hpp"
#include "simulation/DoctorBehaviorTree.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <stdexcept>
#include <sstream>
#include <unordered_set>

namespace simulation {
namespace {

constexpr double startingFunds = 1000.0;
constexpr int treatmentIncome = 80;
constexpr int routineArrivalMinimum = 1;
constexpr int routineArrivalMaximum = 2;

double staffSalary(const core::StaffMember& member) {
    if (member.getRole() == core::StaffRole::Doctor) {
        switch (member.getGrade()) {
        case core::StaffGrade::Junior: return 40.0;
        case core::StaffGrade::Experienced: return 60.0;
        case core::StaffGrade::Expert: return 90.0;
        }
    }
    switch (member.getGrade()) {
    case core::StaffGrade::Junior: return 25.0;
    case core::StaffGrade::Experienced: return 40.0;
    case core::StaffGrade::Expert: return 60.0;
    }
    return 0.0;
}

void recordLevelUp(TurnReport& report, int staffId) {
    if (std::find(report.leveledUpStaffIds.begin(),
                  report.leveledUpStaffIds.end(), staffId) ==
        report.leveledUpStaffIds.end()) {
        report.leveledUpStaffIds.push_back(staffId);
    }
}

void addSupply(TreatmentRequirements& needs, core::SupplyType supply,
               int quantity = 1) {
    needs.supplies[static_cast<std::size_t>(supply)] += quantity;
}

} // namespace

int requiredTreatmentEffort(const core::Patient& patient) {
    if (patient.getInjuries().empty()) {
        return 1;
    }
    int maximumSeverity = 0;
    for (const core::Injury& injury : patient.getInjuries()) {
        maximumSeverity = std::max(maximumSeverity, injury.getseverity());
    }
    return static_cast<int>(patient.getInjuries().size()) + maximumSeverity - 1;
}

TreatmentRequirements getTreatmentRequirements(const core::Patient& patient) {
    TreatmentRequirements needs;
    for (const core::Injury& injury : patient.getInjuries()) {
        switch (injury.gettypeinjury()) {
        case core::Fracture:
            addSupply(needs, core::SupplyType::Medicankit_Big);
            needs.needsXray = true;
            if (injury.getseverity() >= 3) {
                addSupply(needs, core::SupplyType::Bloodbag);
            }
            break;
        case core::Burn:
            addSupply(needs, core::SupplyType::burn_kit);
            addSupply(needs, core::SupplyType::Medicalkit_little);
            if (injury.getseverity() >= 3) {
                addSupply(needs, core::SupplyType::oxygen);
                needs.needsRespirator = true;
            }
            break;
        case core::Cut:
            addSupply(needs, core::SupplyType::Bandage);
            addSupply(needs, core::SupplyType::alcohol);
            if (injury.getseverity() >= 2) {
                addSupply(needs, core::SupplyType::Medicalkit_little);
            }
            break;
        case core::Fever:
            addSupply(needs, core::SupplyType::Antibiotic);
            addSupply(needs, core::SupplyType::Paracetamol);
            if (injury.getseverity() >= 3) {
                addSupply(needs, core::SupplyType::oxygen);
            }
            needs.needsBloodAnalyzer = true;
            break;
        }
    }
    // A stocked pack can cover matching wounds during the same visit.
    for (int& quantity : needs.supplies) {
        quantity = std::min(quantity, 1);
    }
    return needs;
}

Simulation::Simulation(std::uint32_t seed)
    : rng_(seed), patientGenerator_(seed), resources_(startingFunds) {
    resources_.addsupply(core::SupplyType::Medicankit_Big, 3);
    resources_.addsupply(core::SupplyType::Medicalkit_little, 8);
    resources_.addsupply(core::SupplyType::Bandage, 8);
    resources_.addsupply(core::SupplyType::burn_kit, 4);
    resources_.addsupply(core::SupplyType::Bloodbag, 3);
    resources_.addsupply(core::SupplyType::Antibiotic, 6);
    resources_.addsupply(core::SupplyType::Paracetamol, 6);
    resources_.addsupply(core::SupplyType::oxygen, 3);
    resources_.addsupply(core::SupplyType::alcohol, 8);
    resources_.addmachine(core::MachineType::Xray, 1);
    resources_.addmachine(core::MachineType::Respirator, 1);
    resources_.addmachine(core::MachineType::blood_analyzer, 1);

    staff_.emplace_back(nextStaffId_++, core::StaffRole::Doctor);
    staff_.emplace_back(nextStaffId_++, core::StaffRole::Doctor);
    staff_.emplace_back(nextStaffId_++, core::StaffRole::Nurse);
    staff_.emplace_back(nextStaffId_++, core::StaffRole::Nurse);
}

TurnPreview Simulation::beginTurn() {
    if (isGameOver()) {
        throw std::logic_error("The hospital has closed because its reputation reached zero");
    }
    if (turnPrepared_) {
        throw std::logic_error("The current turn must be resolved first");
    }

    ++turn_;
    const int shift = (turn_ - 1) % 2 + 1;
    if (shift == 1) {
        dayEvent_ = generateEvent();
        secondShiftEventPatients_ = dayEvent_.totalAdditionalPatients / 2;
    }
    currentEvent_ = dayEvent_;
    currentEvent_.additionalPatients =
        shift == 1 ? dayEvent_.totalAdditionalPatients - secondShiftEventPatients_
                   : secondShiftEventPatients_;
    addArrivals(currentEvent_, currentArrivals_);
    turnPrepared_ = true;
    return {turn_, (turn_ - 1) / 2 + 1, (turn_ - 1) % 2 + 1,
            currentEvent_, currentArrivals_, waitingPatients_};
}

TurnReport Simulation::resolveTurn(const TurnPlan& plan) {
    if (!turnPrepared_) {
        throw std::logic_error("Call beginTurn before resolving a turn");
    }

    TurnReport report;
    report.turn = turn_;
    report.day = (turn_ - 1) / 2 + 1;
    report.shift = (turn_ - 1) % 2 + 1;
    report.event = currentEvent_;
    report.newArrivals = currentArrivals_;
    applyPurchases(plan, report);

    std::unordered_set<int> rejected(plan.rejectedPatientIds.begin(),
                                     plan.rejectedPatientIds.end());
    auto firstKept = std::remove_if(
        waitingPatients_.begin(), waitingPatients_.end(),
        [&](const PatientCase& patientCase) {
            if (rejected.count(patientCase.patient.getid()) == 0) {
                return false;
            }
            report.rejectedPatientIds.push_back(patientCase.patient.getid());
            return true;
        });
    waitingPatients_.erase(firstKept, waitingPatients_.end());
    reputation_ = std::max(0, reputation_ -
                                   static_cast<int>(report.rejectedPatientIds.size()) * 3);

    std::unordered_map<int, int> staffLoads;
    std::unordered_set<int> handledPatientIds;

    for (const int patientId : plan.treatmentOrder) {
        if (rejected.count(patientId) != 0 ||
            !handledPatientIds.insert(patientId).second) {
            continue;
        }
        treatPatient(patientId, report, staffLoads);
    }

    triageHeap_.clear();
    for (const PatientCase& patientCase : waitingPatients_) {
        if (handledPatientIds.count(patientCase.patient.getid()) == 0) {
            int maximumSeverity = 1;
            for (const core::Injury& injury : patientCase.patient.getInjuries()) {
                maximumSeverity = std::max(maximumSeverity, injury.getseverity());
            }
            triageHeap_.insert({effectivePriority(patientCase), maximumSeverity,
                                patientCase.waitingTurns,
                                patientCase.patient.getid(),
                                ageUrgency(patientCase.patient)});
        }
    }

    while (!triageHeap_.empty()) {
        const int patientId = triageHeap_.popMostUrgent();
        handledPatientIds.insert(patientId);
        treatPatient(patientId, report, staffLoads);
    }

    std::unordered_set<int> treated(report.treatedPatientIds.begin(),
                                    report.treatedPatientIds.end());
    auto afterTreatment = std::remove_if(
        waitingPatients_.begin(), waitingPatients_.end(),
        [&](const PatientCase& patientCase) {
            return treated.count(patientCase.patient.getid()) != 0;
        });
    waitingPatients_.erase(afterTreatment, waitingPatients_.end());

    int unservedRejectedCount = 0;
    for (auto patientIt = waitingPatients_.begin();
         patientIt != waitingPatients_.end();) {
        ++patientIt->waitingTurns;
        int maximumSeverity = 1;
        for (const core::Injury& injury : patientIt->patient.getInjuries()) {
            maximumSeverity = std::max(maximumSeverity, injury.getseverity());
        }
        // Critical trauma deteriorates rapidly: two untreated shifts can be fatal.
        const int healthLoss = maximumSeverity >= 3
                                   ? 55
                                   : 6 + maximumSeverity * 3;
        patientIt->health = std::max(0, patientIt->health -
                                        healthLoss);
        if (patientIt->health == 0) {
            report.lostPatientIds.push_back(patientIt->patient.getid());
            report.lostPatients.push_back(*patientIt);
            patientIt = waitingPatients_.erase(patientIt);
            reputation_ = std::max(0, reputation_ - 12);
            continue;
        }
        if (patientIt->waitingTurns >= 2) {
            reputation_ = std::max(0, reputation_ - 1);
        }
        if (plan.rejectUnservedPatients) {
            report.rejectedPatientIds.push_back(patientIt->patient.getid());
            ++unservedRejectedCount;
        } else {
            report.waitingPatientIds.push_back(patientIt->patient.getid());
        }
        ++patientIt;
    }
    if (plan.rejectUnservedPatients) {
        reputation_ = std::max(0, reputation_ - unservedRejectedCount * 3);
        waitingPatients_.clear();
    }

    for (core::StaffMember& member : staff_) {
        if (!member.isOnDuty()) {
            member.restShift();
            continue;
        }
        if (member.completeWorkShift()) {
            recordLevelUp(report, member.getId());
        }
        const double salary = staffSalary(member);
        if (resources_.spendfounds(salary)) {
            report.expenses += salary;
            report.salaryExpenses += salary;
        } else {
            reputation_ = std::max(0, reputation_ - 2);
        }
    }

    if (report.shift == 2) {
        report.stateGrant = governmentGrantForReputation(reputation_);
        resources_.addfounds(report.stateGrant);
        report.income += report.stateGrant;
    }

    report.reputation = reputation_;
    turnPrepared_ = false;
    currentArrivals_ = 0;
    return report;
}

bool Simulation::save(std::ostream& output) const {
    if (turnPrepared_) {
        return false;
    }

    std::ostringstream engineState;
    engineState << rng_;
    output << "EMERGENCY_TYCOON_SAVE 1\n"
           << std::quoted(engineState.str()) << '\n'
           << std::quoted(patientGenerator_.getEngineState()) << ' '
           << patientGenerator_.getNextId() << '\n'
           << turn_ << ' ' << reputation_ << ' ' << nextStaffId_ << ' '
           << secondShiftEventPatients_ << ' ' << currentArrivals_ << '\n';

    const auto writeEvent = [&output](const Event& event) {
        output << static_cast<int>(event.type) << ' '
               << event.additionalPatients << ' '
               << event.totalAdditionalPatients << ' '
               << std::quoted(event.description) << '\n';
    };
    writeEvent(dayEvent_);
    writeEvent(currentEvent_);

    output << resources_.getfounds();
    for (int index = 0;
         index < static_cast<int>(core::SupplyType::Count); ++index) {
        output << ' ' << resources_.getsupply(
                           static_cast<core::SupplyType>(index));
    }
    for (int index = 0;
         index < static_cast<int>(core::MachineType::Count); ++index) {
        output << ' ' << resources_.getmachine(
                           static_cast<core::MachineType>(index));
    }
    output << '\n' << staff_.size() << '\n';
    for (const core::StaffMember& member : staff_) {
        output << member.getId() << ' '
               << static_cast<int>(member.getRole()) << ' '
               << static_cast<int>(member.getGrade()) << ' '
               << member.getLevel() << ' ' << member.getExperience() << ' '
               << member.getFatigue() << ' ' << member.isOnDuty() << '\n';
    }

    output << waitingPatients_.size() << '\n';
    for (const PatientCase& patientCase : waitingPatients_) {
        const core::Patient& patient = patientCase.patient;
        output << patient.getid() << ' ' << std::quoted(patient.getname()) << ' '
               << static_cast<int>(patient.getpriority()) << ' '
               << static_cast<int>(patient.getpersonality()) << ' '
               << static_cast<int>(patient.getgender()) << ' '
               << patient.getage() << ' ' << patientCase.waitingTurns << ' '
               << patientCase.health << ' ' << patientCase.insured << ' '
               << patient.getInjuries().size() << '\n';
        for (const core::Injury& injury : patient.getInjuries()) {
            output << static_cast<int>(injury.gettypeinjury()) << ' '
                   << injury.getseverity() << '\n';
        }
    }
    return static_cast<bool>(output);
}

bool Simulation::load(std::istream& input) {
    std::string signature;
    int version = 0;
    if (!(input >> signature >> version) ||
        signature != "EMERGENCY_TYCOON_SAVE" || version != 1) {
        return false;
    }

    std::string rngState;
    std::string patientRngState;
    int patientNextId = 0;
    if (!(input >> std::quoted(rngState) >> std::quoted(patientRngState) >>
          patientNextId)) {
        return false;
    }
    std::mt19937 restoredRng;
    std::istringstream rngInput(rngState);
    if (!(rngInput >> restoredRng) || patientNextId < 1) {
        return false;
    }

    int restoredTurn = 0;
    int restoredReputation = 0;
    int restoredNextStaffId = 0;
    int restoredSecondShiftPatients = 0;
    int restoredArrivals = 0;
    if (!(input >> restoredTurn >> restoredReputation >> restoredNextStaffId >>
          restoredSecondShiftPatients >> restoredArrivals) ||
        restoredTurn < 0 || restoredReputation < 0 || restoredReputation > 100 ||
        restoredNextStaffId < 1 || restoredSecondShiftPatients < 0 ||
        restoredArrivals != 0) {
        return false;
    }

    const auto readEvent = [&input](Event& event) {
        int eventType = 0;
        if (!(input >> eventType >> event.additionalPatients >>
              event.totalAdditionalPatients >> std::quoted(event.description))) {
            return false;
        }
        if (eventType < static_cast<int>(EventType::Routine) ||
            eventType > static_cast<int>(EventType::Epidemic) ||
            event.additionalPatients < 0 || event.totalAdditionalPatients < 0 ||
            event.additionalPatients > event.totalAdditionalPatients ||
            event.totalAdditionalPatients > 10) {
            return false;
        }
        event.type = static_cast<EventType>(eventType);
        return true;
    };
    Event restoredDayEvent;
    Event restoredCurrentEvent;
    if (!readEvent(restoredDayEvent) || !readEvent(restoredCurrentEvent)) {
        return false;
    }

    double restoredFunds = 0.0;
    if (!(input >> restoredFunds) || restoredFunds < 0.0) {
        return false;
    }
    core::Resources restoredResources(restoredFunds);
    int totalSupply = 0;
    for (int index = 0;
         index < static_cast<int>(core::SupplyType::Count); ++index) {
        int quantity = 0;
        if (!(input >> quantity) || quantity < 0) {
            return false;
        }
        totalSupply += quantity;
        if (totalSupply > core::Resources::supplyStorageCapacity) {
            return false;
        }
        restoredResources.addsupply(static_cast<core::SupplyType>(index), quantity);
    }
    for (int index = 0;
         index < static_cast<int>(core::MachineType::Count); ++index) {
        int quantity = 0;
        if (!(input >> quantity) || quantity < 0 || quantity > 100) {
            return false;
        }
        restoredResources.addmachine(static_cast<core::MachineType>(index), quantity);
    }

    std::size_t staffCount = 0;
    if (!(input >> staffCount) || staffCount > 1000) {
        return false;
    }
    std::vector<core::StaffMember> restoredStaff;
    restoredStaff.reserve(staffCount);
    int largestStaffId = 0;
    for (std::size_t index = 0; index < staffCount; ++index) {
        int id = 0;
        int roleValue = 0;
        int gradeValue = 0;
        int level = 0;
        int experience = 0;
        int fatigue = 0;
        bool onDuty = false;
        if (!(input >> id >> roleValue >> gradeValue >> level >> experience >>
              fatigue >> onDuty) ||
            id < 1 || roleValue < 0 || roleValue > 1 || gradeValue < 0 ||
            gradeValue > 2) {
            return false;
        }
        core::StaffMember member(id, static_cast<core::StaffRole>(roleValue),
                                 static_cast<core::StaffGrade>(gradeValue));
        if (!member.restoreProgress(level, experience, fatigue, onDuty)) {
            return false;
        }
        largestStaffId = std::max(largestStaffId, id);
        restoredStaff.push_back(member);
    }
    if (restoredNextStaffId <= largestStaffId) {
        return false;
    }

    std::size_t patientCount = 0;
    if (!(input >> patientCount) || patientCount > 10000) {
        return false;
    }
    std::vector<PatientCase> restoredPatients;
    restoredPatients.reserve(patientCount);
    int largestPatientId = 0;
    for (std::size_t index = 0; index < patientCount; ++index) {
        int id = 0;
        std::string name;
        int priorityValue = 0;
        int personalityValue = 0;
        int genderValue = 0;
        int age = 0;
        int waitingTurns = 0;
        int health = 0;
        bool insured = false;
        std::size_t injuryCount = 0;
        if (!(input >> id >> std::quoted(name) >> priorityValue >> personalityValue >>
              genderValue >> age >> waitingTurns >> health >> insured >>
              injuryCount) ||
            id < 1 || priorityValue < 1 || priorityValue > 3 ||
            personalityValue < 0 || personalityValue > 2 || genderValue < 0 ||
            genderValue > 2 || age < 6 || age > 120 || waitingTurns < 0 ||
            health < 1 || health > 100 || injuryCount > 20) {
            return false;
        }

        core::Patient patient(id, name, static_cast<core::Priority>(priorityValue),
                              static_cast<core::Personality>(personalityValue),
                              static_cast<core::Gender>(genderValue), age);
        for (std::size_t injuryIndex = 0; injuryIndex < injuryCount;
             ++injuryIndex) {
            int typeValue = 0;
            int severity = 0;
            if (!(input >> typeValue >> severity) || typeValue < 0 ||
                typeValue > 3 || severity < 1 || severity > 3) {
                return false;
            }
            const core::Injury injury(static_cast<core::InjuryType>(typeValue),
                                      severity);
            patient.addInjury(injury);
            const std::string key =
                "Injury_" + std::to_string(injuryIndex + 1);
            const std::string value =
                core::toString(injury.gettypeinjury()) + " (Severity: " +
                std::to_string(severity) + ")";
            patient.addhistory(key, value);
        }
        largestPatientId = std::max(largestPatientId, id);
        restoredPatients.push_back(
            {std::move(patient), waitingTurns, health, insured});
    }
    if (patientNextId <= largestPatientId || restoredSecondShiftPatients > 10) {
        return false;
    }

    std::mt19937 restoredPatientRng;
    std::istringstream patientRngInput(patientRngState);
    if (!(patientRngInput >> restoredPatientRng)) {
        return false;
    }

    rng_ = restoredRng;
    if (!patientGenerator_.restoreState(patientRngState, patientNextId)) {
        return false;
    }
    resources_ = std::move(restoredResources);
    staff_ = std::move(restoredStaff);
    waitingPatients_ = std::move(restoredPatients);
    nextStaffId_ = restoredNextStaffId;
    turn_ = restoredTurn;
    reputation_ = restoredReputation;
    turnPrepared_ = false;
    dayEvent_ = std::move(restoredDayEvent);
    currentEvent_ = std::move(restoredCurrentEvent);
    secondShiftEventPatients_ = restoredSecondShiftPatients;
    currentArrivals_ = 0;
    triageHeap_.clear();
    return true;
}

bool Simulation::hireStaff(core::StaffRole role, core::StaffGrade grade) {
    const int cost = hireCost(role, grade);
    if (!resources_.spendfounds(cost)) {
        return false;
    }
    staff_.emplace_back(nextStaffId_++, role, grade);
    return true;
}

bool Simulation::upgradeStaff(int staffId) {
    core::StaffMember* member = findStaff(staffId);
    if (member == nullptr || member->isAtLevelCap()) {
        return false;
    }
    const int cost = upgradeCost(staffId);
    if (!resources_.spendfounds(cost)) {
        return false;
    }
    member->addExperience(member->getExperienceToNextLevel() -
                          member->getExperience());
    return true;
}

bool Simulation::setStaffOnDuty(int staffId, bool onDuty) {
    core::StaffMember* member = findStaff(staffId);
    if (member == nullptr) {
        return false;
    }
    member->setOnDuty(onDuty);
    return true;
}

int Simulation::upgradeCost(int staffId) const {
    const core::StaffMember* member = findStaff(staffId);
    return member == nullptr || member->isAtLevelCap()
               ? 0
               : member->getLevel() * 180;
}

bool Simulation::upgradeMachine(core::MachineType machine) {
    const int cost = machineUpgradeCost(machine);
    if (cost == 0 || !resources_.spendfounds(cost)) {
        return false;
    }
    resources_.addmachine(machine, 1);
    return true;
}

bool Simulation::purchaseSupply(core::SupplyType supply, int quantity) {
    const int supplyIndex = static_cast<int>(supply);
    if (supplyIndex < 0 ||
        supplyIndex >= static_cast<int>(core::SupplyType::Count) ||
        quantity <= 0 ||
        !resources_.canStoreSupply(quantity)) {
        return false;
    }
    const int unitPrice = supplyPrice(supply);
    const double cost = static_cast<double>(unitPrice) * quantity;
    if (unitPrice <= 0 || !resources_.spendfounds(cost)) {
        return false;
    }
    resources_.addsupply(supply, quantity);
    return true;
}

int Simulation::machineUpgradeCost(core::MachineType machine) const {
    if (machine == core::MachineType::Count) {
        return 0;
    }
    const int level = resources_.getmachine(machine);
    return level >= 3 ? 0 : (level + 1) * 350;
}

int Simulation::effectiveTreatmentEffort(const core::Patient& patient) const {
    int effort = requiredTreatmentEffort(patient);
    const TreatmentRequirements needs = getTreatmentRequirements(patient);
    if (needs.needsXray) {
        effort -= std::max(0, resources_.getmachine(core::MachineType::Xray) - 1);
    }
    if (needs.needsRespirator) {
        effort -= std::max(
            0, resources_.getmachine(core::MachineType::Respirator) - 1);
    }
    if (needs.needsBloodAnalyzer) {
        effort -= std::max(
            0, resources_.getmachine(core::MachineType::blood_analyzer) - 1);
    }
    return std::max(1, effort);
}

int Simulation::hireCost(core::StaffRole role, core::StaffGrade grade) const {
    if (role == core::StaffRole::Doctor) {
        switch (grade) {
        case core::StaffGrade::Junior: return 250;
        case core::StaffGrade::Experienced: return 500;
        case core::StaffGrade::Expert: return 900;
        }
    }
    switch (grade) {
    case core::StaffGrade::Junior: return 160;
    case core::StaffGrade::Experienced: return 350;
    case core::StaffGrade::Expert: return 650;
    }
    return 0;
}

int Simulation::getTurn() const {
    return turn_;
}

int Simulation::getDay() const {
    return turnPrepared_ ? (turn_ - 1) / 2 + 1 : turn_ / 2 + 1;
}

int Simulation::getShift() const {
    return turnPrepared_ ? (turn_ - 1) % 2 + 1 : turn_ % 2 + 1;
}

int Simulation::getReputation() const {
    return reputation_;
}

bool Simulation::isGameOver() const {
    return reputation_ == 0;
}

bool Simulation::isTurnPrepared() const {
    return turnPrepared_;
}

double Simulation::getFunds() const {
    return resources_.getfounds();
}

const core::Resources& Simulation::getResources() const {
    return resources_;
}

const std::vector<core::StaffMember>& Simulation::getStaff() const {
    return staff_;
}

const std::vector<PatientCase>& Simulation::getWaitingPatients() const {
    return waitingPatients_;
}

int Simulation::supplyPrice(core::SupplyType supply) {
    switch (supply) {
    case core::SupplyType::Medicankit_Big: return 55;
    case core::SupplyType::Medicalkit_little: return 25;
    case core::SupplyType::Bandage: return 12;
    case core::SupplyType::burn_kit: return 35;
    case core::SupplyType::Bloodbag: return 45;
    case core::SupplyType::Antibiotic: return 30;
    case core::SupplyType::Paracetamol: return 8;
    case core::SupplyType::oxygen: return 20;
    case core::SupplyType::alcohol: return 5;
    case core::SupplyType::Count: break;
    }
    return 0;
}

int Simulation::insuranceAdoptionPercent(int reputation) {
    return std::clamp(reputation, 0, 100);
}

int Simulation::insuranceClaimPayment() {
    return 45;
}

int Simulation::governmentGrantForReputation(int reputation) {
    return insuranceAdoptionPercent(reputation) * 2;
}

Event Simulation::generateEvent() {
    std::uniform_int_distribution<int> distribution(0, 999);
    const int roll = distribution(rng_);
    if (roll < 900) {
        return {EventType::Routine, 0, 0,
                "Sin incidente especial; la ciudad mantiene su ritmo habitual."};
    }
    if (roll < 925) {
        return {EventType::TrafficAccident, 3, 3,
                "Un accidente múltiple deja varios heridos; el flujo extra se reparte entre ambos turnos."};
    }
    if (roll < 940) {
        return {EventType::UniversityFight, 2, 2,
                "Una pelea entre universitarios deja pacientes con lesiones leves y moderadas."};
    }
    if (roll < 955) {
        return {EventType::DomesticDispute, 1, 1,
                "Un incidente de violencia de pareja activa el protocolo de atención privada y segura."};
    }
    if (roll < 960) {
        return {EventType::AttemptedMurder, 1, 1,
                "La ciudad reporta un intento de homicidio; se espera un caso de alta prioridad."};
    }
    if (roll < 970) {
        return {EventType::PoliceRaid, 2, 2,
                "Una redada policial deja heridos que requieren atención de emergencia."};
    }
    if (roll < 995) {
        return {EventType::FootballHooligans, 3, 3,
                "Un altercado entre aficionados de fútbol genera una llegada especial de lesionados."};
    }
    return {EventType::Epidemic, 2, 2,
            "Un brote localizado aumenta los casos con fiebre durante el día."};
}

void Simulation::addArrivals(const Event& event, int& newArrivalCount) {
    std::uniform_int_distribution<int> arrivals(routineArrivalMinimum,
                                                routineArrivalMaximum);
    const int routinePatients = arrivals(rng_);
    newArrivalCount = routinePatients + event.additionalPatients;
    const double insuredRate = insuranceAdoptionPercent(reputation_) / 100.0;
    std::bernoulli_distribution insuranceAdoption(insuredRate);
    for (int index = 0; index < newArrivalCount; ++index) {
        bool forceInjury = false;
        core::InjuryType injury = core::Cut;
        if (index >= routinePatients) {
            switch (event.type) {
            case EventType::TrafficAccident:
            case EventType::AttemptedMurder:
            case EventType::PoliceRaid:
                forceInjury = true;
                injury = core::Fracture;
                break;
            case EventType::UniversityFight:
            case EventType::DomesticDispute:
            case EventType::FootballHooligans:
                forceInjury = true;
                injury = core::Cut;
                break;
            case EventType::Epidemic:
                forceInjury = true;
                injury = core::Fever;
                break;
            case EventType::Routine:
                break;
            }
        }

        core::Patient patient = forceInjury
                                    ? patientGenerator_.generatePatient(injury)
                                    : patientGenerator_.generatePatient();
        const bool insured = insuranceAdoption(rng_);
        waitingPatients_.push_back({std::move(patient), 0, 100, insured});
    }
}

int Simulation::effectivePriority(const PatientCase& patientCase) const {
    return static_cast<int>(patientCase.getTriagePriority());
}

int Simulation::ageUrgency(const core::Patient& patient) {
    return patient.getage() <= 12 || patient.getage() >= 65 ? 1 : 0;
}

bool Simulation::hasRequiredResources(const core::Patient& patient) const {
    const TreatmentRequirements needs = getTreatmentRequirements(patient);
    for (std::size_t index = 0; index < needs.supplies.size(); ++index) {
        if (resources_.getsupply(static_cast<core::SupplyType>(index)) <
            needs.supplies[index]) {
            return false;
        }
    }
    return (!needs.needsXray ||
            resources_.getmachine(core::MachineType::Xray) > 0) &&
           (!needs.needsRespirator ||
            resources_.getmachine(core::MachineType::Respirator) > 0) &&
           (!needs.needsBloodAnalyzer ||
            resources_.getmachine(core::MachineType::blood_analyzer) > 0);
}

bool Simulation::consumeRequiredResources(const core::Patient& patient) {
    if (!hasRequiredResources(patient)) {
        return false;
    }
    const TreatmentRequirements needs = getTreatmentRequirements(patient);
    for (std::size_t index = 0; index < needs.supplies.size(); ++index) {
        if (needs.supplies[index] > 0) {
            resources_.usesupply(static_cast<core::SupplyType>(index),
                                 needs.supplies[index]);
        }
    }
    return true;
}

bool Simulation::treatPatient(int patientId, TurnReport& report,
                              std::unordered_map<int, int>& staffLoads) {
    auto patientIt = std::find_if(
        waitingPatients_.begin(), waitingPatients_.end(),
        [patientId](const PatientCase& patientCase) {
            return patientCase.patient.getid() == patientId;
        });
    if (patientIt == waitingPatients_.end()) {
        return false;
    }

    const int effort = effectiveTreatmentEffort(patientIt->patient);
    auto findAvailable = [this, &staffLoads, effort](core::StaffRole role) {
        core::StaffMember* best = nullptr;
        for (core::StaffMember& member : staff_) {
            if (member.getRole() != role || !member.isOnDuty() ||
                member.getWorkUnitsPerShift() - staffLoads[member.getId()] <
                    effort) {
                continue;
            }
            if (best == nullptr ||
                member.getEffectiveLevel() > best->getEffectiveLevel() ||
                (member.getEffectiveLevel() == best->getEffectiveLevel() &&
                 member.getFatigue() < best->getFatigue())) {
                best = &member;
            }
        }
        return best;
    };

    core::StaffMember* doctor = findAvailable(core::StaffRole::Doctor);
    core::StaffMember* nurse = findAvailable(core::StaffRole::Nurse);
    const DoctorBehaviorTree doctorTree;
    const DoctorAssessment assessment =
        doctorTree.assess(*patientIt, doctor != nullptr, nurse != nullptr,
                          hasRequiredResources(patientIt->patient));
    report.doctorThoughts.push_back(
        {patientId, assessment.thought, assessment.urgencyScore});
    if (!assessment.canTreat ||
        !consumeRequiredResources(patientIt->patient)) {
        return false;
    }

    const TreatmentRequirements consumed =
        getTreatmentRequirements(patientIt->patient);
    for (std::size_t index = 0; index < consumed.supplies.size(); ++index) {
        const int quantity = consumed.supplies[index];
        report.suppliesUsed += quantity;
        report.suppliesConsumedValue +=
            quantity * supplyPrice(static_cast<core::SupplyType>(index));
    }

    const int doctorLevel = doctor->getEffectiveLevel();
    const int nurseLevel = nurse->getEffectiveLevel();
    const int insurancePayment = patientIt->insured ? insuranceClaimPayment() : 0;
    int patientTreatmentIncome = treatmentIncome +
                                 static_cast<int>(patientIt->patient.getpriority()) * 10 +
                                 (doctorLevel - 1) * 10 + (nurseLevel - 1) * 5;
    const bool fatigued = doctor->getFatigue() >= 50 || nurse->getFatigue() >= 50;
    if (fatigued) {
        patientTreatmentIncome = std::max(20, patientTreatmentIncome - 15);
    }
    const int patientReward = patientTreatmentIncome + insurancePayment;
    resources_.addfounds(patientReward);
    report.income += patientReward;
    report.treatmentIncome += patientTreatmentIncome;
    if (patientIt->insured) {
        report.insuranceIncome += insurancePayment;
        ++report.insuredPatientsTreated;
    }
    report.treatedPatientIds.push_back(patientId);

    const int doctorId = doctor->getId();
    const int nurseId = nurse->getId();
    report.treatmentAssignments.push_back({patientId, doctorId, nurseId});
    staffLoads[doctorId] += effort;
    staffLoads[nurseId] += effort;
    if (doctor->addExperience(8)) recordLevelUp(report, doctorId);
    if (nurse->addExperience(8)) recordLevelUp(report, nurseId);
    if (doctorLevel + nurseLevel >= 4 && !fatigued) {
        reputation_ = std::min(100, reputation_ + 1);
    }
    if (doctor->getFatigue() >= 75 || nurse->getFatigue() >= 75) {
        reputation_ = std::max(0, reputation_ - 2);
    }
    return true;
}

void Simulation::applyPurchases(const TurnPlan& plan, TurnReport& report) {
    for (const PurchaseOrder& order : plan.purchases) {
        if (order.quantity <= 0) {
            report.failedPurchases.push_back("La cantidad debe ser mayor que cero.");
            continue;
        }
        if (!resources_.canStoreSupply(order.quantity)) {
            report.failedPurchases.push_back(
                "No hay espacio suficiente en el almacén para " +
                std::to_string(order.quantity) + " x " +
                core::toString(order.supply) + ".");
            continue;
        }
        const double cost =
            static_cast<double>(supplyPrice(order.supply)) * order.quantity;
        if (cost <= 0.0 || !resources_.spendfounds(cost)) {
            report.failedPurchases.push_back(
                "No se pudo comprar " + core::toString(order.supply) + ".");
            continue;
        }
        resources_.addsupply(order.supply, order.quantity);
        report.expenses += cost;
        report.supplyExpenses += cost;
    }
}

core::StaffMember* Simulation::findStaff(int staffId) {
    const auto found = std::find_if(staff_.begin(), staff_.end(),
                                    [staffId](const core::StaffMember& member) {
                                        return member.getId() == staffId;
                                    });
    return found == staff_.end() ? nullptr : &*found;
}

const core::StaffMember* Simulation::findStaff(int staffId) const {
    const auto found = std::find_if(staff_.begin(), staff_.end(),
                                    [staffId](const core::StaffMember& member) {
                                        return member.getId() == staffId;
                                    });
    return found == staff_.end() ? nullptr : &*found;
}

} // namespace simulation
