#include "core/Staff.hpp"

#include <algorithm>
#include <stdexcept>

namespace core {
namespace {

int startingLevel(StaffGrade grade) {
    switch (grade) {
    case StaffGrade::Junior: return 1;
    case StaffGrade::Experienced: return 3;
    case StaffGrade::Expert: return 5;
    }
    return 1;
}

int levelCap(StaffGrade grade) {
    switch (grade) {
    case StaffGrade::Junior: return 3;
    case StaffGrade::Experienced: return 5;
    case StaffGrade::Expert: return 7;
    }
    return 3;
}

} // namespace

StaffMember::StaffMember(int id, StaffRole role, StaffGrade grade)
    : id_(id), role_(role), grade_(grade), level_(startingLevel(grade)),
      maximumLevel_(levelCap(grade)), experience_(0), fatigue_(0), onDuty_(true) {}

int StaffMember::getId() const {
    return id_;
}

StaffRole StaffMember::getRole() const {
    return role_;
}

StaffGrade StaffMember::getGrade() const {
    return grade_;
}

int StaffMember::getLevel() const {
    return level_;
}

int StaffMember::getMaximumLevel() const {
    return maximumLevel_;
}

int StaffMember::getExperience() const {
    return experience_;
}

int StaffMember::getExperienceToNextLevel() const {
    return isAtLevelCap() ? 0 : level_ * 20;
}

int StaffMember::getFatigue() const {
    return fatigue_;
}

int StaffMember::getEffectiveLevel() const {
    return std::max(1, level_ - fatigue_ / 50);
}

int StaffMember::getWorkUnitsPerShift() const {
    return 3 + getEffectiveLevel();
}

bool StaffMember::isOnDuty() const {
    return onDuty_;
}

bool StaffMember::isAtLevelCap() const {
    return level_ >= maximumLevel_;
}

void StaffMember::setOnDuty(bool onDuty) {
    onDuty_ = onDuty;
}

bool StaffMember::addExperience(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("Experience cannot be negative");
    }
    if (isAtLevelCap()) {
        experience_ = 0;
        return false;
    }

    experience_ += amount;
    bool leveledUp = false;
    while (!isAtLevelCap() && experience_ >= getExperienceToNextLevel()) {
        experience_ -= getExperienceToNextLevel();
        ++level_;
        leveledUp = true;
    }
    if (isAtLevelCap()) {
        experience_ = 0;
    }
    return leveledUp;
}

bool StaffMember::completeWorkShift() {
    fatigue_ = std::min(100, fatigue_ + 25);
    return addExperience(4);
}

void StaffMember::restShift() {
    fatigue_ = std::max(0, fatigue_ - 30);
}

bool StaffMember::restoreProgress(int level, int experience, int fatigue,
                                  bool onDuty) {
    if (level < startingLevel(grade_) || level > maximumLevel_ ||
        experience < 0 || fatigue < 0 || fatigue > 100) {
        return false;
    }
    if ((level == maximumLevel_ && experience != 0) ||
        (level < maximumLevel_ && experience >= level * 20)) {
        return false;
    }
    level_ = level;
    experience_ = experience;
    fatigue_ = fatigue;
    onDuty_ = onDuty;
    return true;
}

std::string toString(StaffRole role) {
    return role == StaffRole::Doctor ? "médico" : "enfermero/a";
}

std::string toString(StaffGrade grade) {
    switch (grade) {
    case StaffGrade::Junior: return "junior";
    case StaffGrade::Experienced: return "experimentado/a";
    case StaffGrade::Expert: return "experto/a";
    }
    return "desconocido/a";
}

} // namespace core
