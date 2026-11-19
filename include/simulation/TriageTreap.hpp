#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>

namespace simulation {

struct TriageKey {
    int priority;
    int severity;
    int waitingTurns;
    int patientId;
};

class TriageTreap {
public:
    explicit TriageTreap(std::uint32_t seed);

    bool insert(const TriageKey& key);
    int popMostUrgent();
    bool empty() const noexcept;
    std::size_t size() const noexcept;
    void clear() noexcept;

private:
    struct Node {
        Node(const TriageKey& value, std::uint32_t heapRank);

        TriageKey key;
        std::uint32_t heapRank;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };

    static bool comesBefore(const TriageKey& lhs, const TriageKey& rhs);
    static int popLeftmost(std::unique_ptr<Node>& root);
    static void rotateLeft(std::unique_ptr<Node>& root);
    static void rotateRight(std::unique_ptr<Node>& root);
    bool insertNode(std::unique_ptr<Node>& root, const TriageKey& key,
                    std::uint32_t heapRank);

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
    std::mt19937 rng_;
};

} // namespace simulation
