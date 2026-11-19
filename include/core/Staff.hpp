#pragma once

#include <string>

namespace core {

enum class StaffRole {
    Doctor,
    Nurse
};

enum class StaffGrade {
    Junior,
    Experienced,
    Expert
};

class StaffMember {
public:
    StaffMember(int id, StaffRole role, StaffGrade grade = StaffGrade::Junior);

    int getId() const;
    StaffRole getRole() const;
    StaffGrade getGrade() const;
    int getLevel() const;
    int getMaximumLevel() const;
    int getExperience() const;
    int getExperienceToNextLevel() const;
    int getFatigue() const;
    int getEffectiveLevel() const;
    int getWorkUnitsPerShift() const;
    bool isOnDuty() const;
    bool isAtLevelCap() const;

    void setOnDuty(bool onDuty);
    bool addExperience(int amount);
    bool completeWorkShift();
    void restShift();
    bool restoreProgress(int level, int experience, int fatigue, bool onDuty);

private:
    int id_;
    StaffRole role_;
    StaffGrade grade_;
    int level_;
    int maximumLevel_;
    int experience_;
    int fatigue_;
    bool onDuty_;
};

std::string toString(StaffRole role);
std::string toString(StaffGrade grade);

} // namespace core
