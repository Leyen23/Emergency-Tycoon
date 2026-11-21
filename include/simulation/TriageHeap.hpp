#pragma once

#include "simulation/TriageKey.hpp"

#include <cstddef>
#include <queue>
#include <unordered_set>
#include <vector>

namespace simulation {

// Binary heap stored contiguously by std::priority_queue; top is most urgent.
class TriageHeap {
public:
    bool insert(const TriageKey& key);
    int popMostUrgent();
    bool empty() const noexcept;
    std::size_t size() const noexcept;
    void clear() noexcept;

private:
    struct LessUrgent {
        bool operator()(const TriageKey& lhs, const TriageKey& rhs) const;
    };

    std::priority_queue<TriageKey, std::vector<TriageKey>, LessUrgent> patients_;
    std::unordered_set<int> patientIds_;
};

} // namespace simulation
