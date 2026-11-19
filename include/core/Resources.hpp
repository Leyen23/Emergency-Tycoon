#pragma once

#include <array>
#include <string>

namespace core {

enum class SupplyType {
    Medicankit_Big,
    Medicalkit_little,
    Bandage,
    burn_kit,
    Bloodbag,
    Antibiotic,
    Paracetamol,
    oxygen,
    alcohol,
    Count
};

enum class MachineType {
    Xray,
    Respirator,
    blood_analyzer,
    Count
};

class Resources {
public:
    static constexpr int supplyStorageCapacity = 80;

    explicit Resources(double initialFunds = 0.0);

    double getfounds() const;
    int getsupply() const;
    int getsupply(SupplyType item) const;
    int getStorageUsed() const;
    int getStorageCapacity() const;
    bool canStoreSupply(int quantity) const;
    int getmachine(MachineType machine) const;

    void addfounds(double amount);
    bool spendsfounds(double amount) const;
    bool spendfounds(double amount);
    void addsupply(SupplyType item, int quantity);
    void addmachine(MachineType machine, int quantity);
    bool usesupply(SupplyType item, int quantity = 1);
    bool removemachine(MachineType machine, int quantity = 1);

private:
    static constexpr std::size_t supplyCount =
        static_cast<std::size_t>(SupplyType::Count);
    static constexpr std::size_t machineCount =
        static_cast<std::size_t>(MachineType::Count);

    double founds_;
    std::array<int, supplyCount> supplies_{};
    std::array<int, machineCount> machines_{};
};

std::string toString(SupplyType type);
std::string toString(MachineType type);

} // namespace core
