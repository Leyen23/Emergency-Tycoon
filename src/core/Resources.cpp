#include "core/Resources.hpp"

#include <algorithm>
#include <stdexcept>

namespace core {
namespace {
template <typename Enum, std::size_t Size>
std::size_t indexOf(Enum value, const std::array<int, Size>& values) {
    const auto index = static_cast<std::size_t>(value);
    if (index >= values.size()) {
        throw std::out_of_range("Resource type is out of range");
    }
    return index;
}
} // namespace

Resources::Resources(double initialFunds)
    : founds_(std::max(0.0, initialFunds)) {}

double Resources::getfounds() const {
    return founds_;
}

int Resources::getsupply() const {
    int total = 0;
    for (const int quantity : supplies_) {
        total += quantity;
    }
    return total;
}

int Resources::getStorageUsed() const {
    return getsupply();
}

int Resources::getStorageCapacity() const {
    return supplyStorageCapacity;
}

bool Resources::canStoreSupply(int quantity) const {
    return quantity >= 0 &&
           quantity <= supplyStorageCapacity - getStorageUsed();
}

int Resources::getsupply(SupplyType item) const {
    return supplies_[indexOf(item, supplies_)];
}

int Resources::getmachine(MachineType machine) const {
    return machines_[indexOf(machine, machines_)];
}

void Resources::addfounds(double amount) {
    if (amount > 0.0) {
        founds_ += amount;
    }
}

bool Resources::spendsfounds(double amount) const {
    return amount >= 0.0 && founds_ >= amount;
}

bool Resources::spendfounds(double amount) {
    if (!spendsfounds(amount)) {
        return false;
    }
    founds_ -= amount;
    return true;
}

void Resources::addsupply(SupplyType item, int quantity) {
    if (!canStoreSupply(quantity)) {
        throw std::invalid_argument("Supply quantity exceeds warehouse capacity");
    }
    supplies_[indexOf(item, supplies_)] += quantity;
}

void Resources::addmachine(MachineType machine, int quantity) {
    if (quantity < 0) {
        throw std::invalid_argument("Machine quantity cannot be negative");
    }
    machines_[indexOf(machine, machines_)] += quantity;
}

bool Resources::usesupply(SupplyType item, int quantity) {
    if (quantity < 0) {
        return false;
    }
    int& available = supplies_[indexOf(item, supplies_)];
    if (available < quantity) {
        return false;
    }
    available -= quantity;
    return true;
}

bool Resources::removemachine(MachineType machine, int quantity) {
    if (quantity < 0) {
        return false;
    }
    int& available = machines_[indexOf(machine, machines_)];
    if (available < quantity) {
        return false;
    }
    available -= quantity;
    return true;
}

std::string toString(SupplyType type) {
    switch (type) {
    case SupplyType::Medicankit_Big: return "botiquín avanzado";
    case SupplyType::Medicalkit_little: return "botiquín básico";
    case SupplyType::Bandage: return "vendaje";
    case SupplyType::burn_kit: return "kit para quemaduras";
    case SupplyType::Bloodbag: return "bolsa de sangre";
    case SupplyType::Antibiotic: return "antibiótico";
    case SupplyType::Paracetamol: return "analgésico";
    case SupplyType::oxygen: return "oxígeno";
    case SupplyType::alcohol: return "alcohol";
    case SupplyType::Count: break;
    }
    return "insumo desconocido";
}

std::string toString(MachineType type) {
    switch (type) {
    case MachineType::Xray: return "rayos X";
    case MachineType::Respirator: return "respirador";
    case MachineType::blood_analyzer: return "analizador de sangre";
    case MachineType::Count: break;
    }
    return "equipo desconocido";
}

} // namespace core
