#pragma once

#include "core/GeneratorPatient.hpp"
#include "core/Resources.hpp"
#include "core/Staff.hpp"
#include "simulation/TriageHeap.hpp"
#include "simulation/Event.hpp"

#include <array>
#include <cstdint>
#include <iosfwd>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace simulation {

int requiredTreatmentEffort(const core::Patient& patient);

struct TreatmentRequirements {
    std::array<int, static_cast<std::size_t>(core::SupplyType::Count)> supplies{};
    bool needsXray = false;
    bool needsRespirator = false;
    bool needsBloodAnalyzer = false;
};

TreatmentRequirements getTreatmentRequirements(const core::Patient& patient);

struct PatientCase {
    core::Patient patient;
    int waitingTurns = 0;
    int health = 100;
    bool insured = false;

    core::Priority getTriagePriority() const {
        const int priority = static_cast<int>(patient.getpriority()) +
                             waitingTurns / 2;
        return static_cast<core::Priority>(priority > 3 ? 3 : priority);
    }

    core::TriageColor getTriageColor() const {
        return health <= 0 ? core::TriageColor::Black
                           : core::triageColorForPriority(getTriagePriority());
    }
};

struct PurchaseOrder {
    core::SupplyType supply;
    int quantity = 0;
};

struct TurnPlan {
    // Try these patients first, in the order selected by the player.
    std::vector<int> treatmentOrder;
    // Explicitly discharge patients without treatment. Other patients are triaged automatically.
    std::vector<int> rejectedPatientIds;
    std::vector<PurchaseOrder> purchases;
    // Close the day by rejecting any patients that the team could not treat.
    bool rejectUnservedPatients = false;
};

struct TurnPreview {
    int turn = 0;
    int day = 0;
    int shift = 0;
    Event event;
    int newArrivals = 0;
    std::vector<PatientCase> patients;
};

struct DoctorThought {
    int patientId = 0;
    std::string explanation;
    int urgencyScore = 0;
};

struct TreatmentAssignment {
    int patientId = 0;
    int doctorId = 0;
    int nurseId = 0;
};

struct TurnReport {
    int turn = 0;
    int day = 0;
    int shift = 0;
    Event event;
    int newArrivals = 0;
    std::vector<int> treatedPatientIds;
    std::vector<int> rejectedPatientIds;
    std::vector<int> waitingPatientIds;
    std::vector<int> lostPatientIds;
    std::vector<PatientCase> lostPatients;
    std::vector<DoctorThought> doctorThoughts;
    std::vector<TreatmentAssignment> treatmentAssignments;
    std::vector<int> leveledUpStaffIds;
    std::vector<std::string> failedPurchases;
    double income = 0.0;
    double treatmentIncome = 0.0;
    double insuranceIncome = 0.0;
    int insuredPatientsTreated = 0;
    int stateGrant = 0;
    double expenses = 0.0;
    double supplyExpenses = 0.0;
    double salaryExpenses = 0.0;
    int suppliesUsed = 0;
    double suppliesConsumedValue = 0.0;
    int reputation = 0;
};

class Simulation {
public:
    explicit Simulation(std::uint32_t seed = std::random_device{}());

    TurnPreview beginTurn();
    TurnReport resolveTurn(const TurnPlan& plan = {});
    bool save(std::ostream& output) const;
    bool load(std::istream& input);

    bool hireStaff(core::StaffRole role,
                   core::StaffGrade grade = core::StaffGrade::Junior);
    bool upgradeStaff(int staffId);
    bool setStaffOnDuty(int staffId, bool onDuty);
    int upgradeCost(int staffId) const;
    bool upgradeMachine(core::MachineType machine);
    bool purchaseSupply(core::SupplyType supply, int quantity = 1);
    int machineUpgradeCost(core::MachineType machine) const;
    int effectiveTreatmentEffort(const core::Patient& patient) const;
    int hireCost(core::StaffRole role,
                 core::StaffGrade grade = core::StaffGrade::Junior) const;

    int getTurn() const;
    int getDay() const;
    int getShift() const;
    int getReputation() const;
    bool isGameOver() const;
    bool isTurnPrepared() const;
    double getFunds() const;
    const core::Resources& getResources() const;
    const std::vector<core::StaffMember>& getStaff() const;
    const std::vector<PatientCase>& getWaitingPatients() const;

    static int supplyPrice(core::SupplyType supply);
    static int insuranceAdoptionPercent(int reputation);
    static int insuranceClaimPayment();
    static int governmentGrantForReputation(int reputation);

private:
    Event generateEvent();
    void addArrivals(const Event& event, int& newArrivalCount);
    int effectivePriority(const PatientCase& patientCase) const;
    static int ageUrgency(const core::Patient& patient);
    bool hasRequiredResources(const core::Patient& patient) const;
    bool consumeRequiredResources(const core::Patient& patient);
    bool treatPatient(int patientId, TurnReport& report,
                      std::unordered_map<int, int>& staffLoads);
    void applyPurchases(const TurnPlan& plan, TurnReport& report);
    core::StaffMember* findStaff(int staffId);
    const core::StaffMember* findStaff(int staffId) const;

    std::mt19937 rng_;
    TriageHeap triageHeap_;
    core::PatientGenerator patientGenerator_;
    core::Resources resources_;
    std::vector<core::StaffMember> staff_;
    std::vector<PatientCase> waitingPatients_;
    int nextStaffId_ = 1;
    int turn_ = 0;
    int reputation_ = 70;
    bool turnPrepared_ = false;
    Event dayEvent_;
    Event currentEvent_;
    int secondShiftEventPatients_ = 0;
    int currentArrivals_ = 0;
};

} // namespace simulation
