#include "simulation/TriageTreap.hpp"

#include <stdexcept>

namespace simulation {

TriageTreap::Node::Node(const TriageKey& value, std::uint32_t rank)
    : key(value), heapRank(rank) {}

TriageTreap::TriageTreap(std::uint32_t seed) : rng_(seed) {}

bool TriageTreap::insert(const TriageKey& key) {
    std::uniform_int_distribution<std::uint32_t> distribution;
    const bool inserted = insertNode(root_, key, distribution(rng_));
    if (inserted) {
        ++size_;
    }
    return inserted;
}

int TriageTreap::popMostUrgent() {
    if (root_ == nullptr) {
        throw std::out_of_range("TriageTreap::popMostUrgent: treap is empty");
    }

    const int patientId = popLeftmost(root_);
    --size_;
    return patientId;
}

bool TriageTreap::empty() const noexcept {
    return size_ == 0;
}

std::size_t TriageTreap::size() const noexcept {
    return size_;
}

void TriageTreap::clear() noexcept {
    root_.reset();
    size_ = 0;
}

bool TriageTreap::comesBefore(const TriageKey& lhs, const TriageKey& rhs) {
    if (lhs.priority != rhs.priority) {
        return lhs.priority > rhs.priority;
    }
    if (lhs.severity != rhs.severity) {
        return lhs.severity > rhs.severity;
    }
    if (lhs.waitingTurns != rhs.waitingTurns) {
        return lhs.waitingTurns > rhs.waitingTurns;
    }
    return lhs.patientId < rhs.patientId;
}

int TriageTreap::popLeftmost(std::unique_ptr<Node>& root) {
    if (root->left == nullptr) {
        const int patientId = root->key.patientId;
        root = std::move(root->right);
        return patientId;
    }
    return popLeftmost(root->left);
}

void TriageTreap::rotateLeft(std::unique_ptr<Node>& root) {
    std::unique_ptr<Node> newRoot = std::move(root->right);
    root->right = std::move(newRoot->left);
    newRoot->left = std::move(root);
    root = std::move(newRoot);
}

void TriageTreap::rotateRight(std::unique_ptr<Node>& root) {
    std::unique_ptr<Node> newRoot = std::move(root->left);
    root->left = std::move(newRoot->right);
    newRoot->right = std::move(root);
    root = std::move(newRoot);
}

bool TriageTreap::insertNode(std::unique_ptr<Node>& root,
                             const TriageKey& key,
                             std::uint32_t heapRank) {
    if (root == nullptr) {
        root = std::make_unique<Node>(key, heapRank);
        return true;
    }
    if (root->key.patientId == key.patientId) {
        return false;
    }

    if (comesBefore(key, root->key)) {
        if (!insertNode(root->left, key, heapRank)) {
            return false;
        }
        if (root->left->heapRank < root->heapRank) {
            rotateRight(root);
        }
    } else {
        if (!insertNode(root->right, key, heapRank)) {
            return false;
        }
        if (root->right->heapRank < root->heapRank) {
            rotateLeft(root);
        }
    }
    return true;
}

} // namespace simulation
