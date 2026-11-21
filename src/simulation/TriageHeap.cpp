#include "simulation/TriageHeap.hpp"

#include <stdexcept>

namespace simulation {

bool TriageHeap::insert(const TriageKey& key) {
    if (!patientIds_.insert(key.patientId).second) return false;
    patients_.push(key);
    return true;
}

int TriageHeap::popMostUrgent() {
    if (patients_.empty()) {
        throw std::out_of_range("TriageHeap::popMostUrgent: heap is empty");
    }
    const int patientId = patients_.top().patientId;
    patients_.pop();
    patientIds_.erase(patientId);
    return patientId;
}

bool TriageHeap::empty() const noexcept {
    return patients_.empty();
}

std::size_t TriageHeap::size() const noexcept {
    return patients_.size();
}

void TriageHeap::clear() noexcept {
    patients_ = {};
    patientIds_.clear();
}

bool TriageHeap::LessUrgent::operator()(const TriageKey& lhs,
                                        const TriageKey& rhs) const {
    if (lhs.priority != rhs.priority) return lhs.priority < rhs.priority;
    if (lhs.severity != rhs.severity) return lhs.severity < rhs.severity;
    if (lhs.ageUrgency != rhs.ageUrgency) return lhs.ageUrgency < rhs.ageUrgency;
    if (lhs.waitingTurns != rhs.waitingTurns) {
        return lhs.waitingTurns < rhs.waitingTurns;
    }
    return lhs.patientId > rhs.patientId;
}

} // namespace simulation
