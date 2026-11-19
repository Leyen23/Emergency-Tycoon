#include "core/GeneratorPatient.hpp"

#include <array>
#include <sstream>
#include <string>

namespace core {

PatientGenerator::PatientGenerator() : rng_(std::random_device{}()) {}

PatientGenerator::PatientGenerator(std::uint32_t seed) : rng_(seed) {}

Patient PatientGenerator::generatePatient() {
    return generatePatientImpl(false, InjuryType::Cut);
}

Patient PatientGenerator::generatePatient(InjuryType primaryInjury) {
    return generatePatientImpl(true, primaryInjury);
}

std::string PatientGenerator::getEngineState() const {
    std::ostringstream output;
    output << rng_;
    return output.str();
}

int PatientGenerator::getNextId() const {
    return nextId_;
}

bool PatientGenerator::restoreState(const std::string& engineState, int nextId) {
    if (nextId < 1) {
        return false;
    }
    std::istringstream input(engineState);
    std::mt19937 restored;
    if (!(input >> restored)) {
        return false;
    }
    rng_ = restored;
    nextId_ = nextId;
    return true;
}

Patient PatientGenerator::generatePatientImpl(bool forcePrimaryInjury,
                                              InjuryType primaryInjury) {
    const Gender gender = generateRandomGender();
    const std::string name = generateRandomName(gender);
    const int age = generateRandomAge();

    std::uniform_int_distribution<int> injuryCountDist(1, 3);
    const int numInjuries = injuryCountDist(rng_);
    std::vector<Injury> injuries;
    injuries.reserve(static_cast<std::size_t>(numInjuries));

    for (int i = 0; i < numInjuries; ++i) {
        const InjuryType type = (i == 0 && forcePrimaryInjury)
                                    ? primaryInjury
                                    : generateRandomInjury();
        injuries.emplace_back(type, generateRandomSeverity());
    }

    int maximumSeverity = 0;
    for (const Injury& injury : injuries) {
        if (injury.getseverity() > maximumSeverity) {
            maximumSeverity = injury.getseverity();
        }
    }
    const Priority priority = maximumSeverity >= 3 ? Priority::High
                              : maximumSeverity == 2 ? Priority::Medium
                                                     : Priority::Low;

    Patient patient(nextId_++, name, priority, generateRandomPersonality(),
                    gender, age);
    for (std::size_t i = 0; i < injuries.size(); ++i) {
        patient.addInjury(injuries[i]);
        const std::string key = "Injury_" + std::to_string(i + 1);
        const std::string value = toString(injuries[i].gettypeinjury()) +
                                  " (Severity: " +
                                  std::to_string(injuries[i].getseverity()) + ")";
        patient.addhistory(key, value);
    }
    return patient;
}

std::string PatientGenerator::generateRandomName(Gender gender) {
    static const std::array<std::string, 10> maleNames = {
        "Alex", "Jesus", "Gustavo", "Jorge", "Leonardo", "Diego",
        "Ivan", "Pedro", "Franklin", "Valmore"};
    static const std::array<std::string, 10> femaleNames = {
        "Saray", "Maria", "Evelyn", "Grace", "Janeth", "Maira",
        "Yoaana", "Sofia", "Sabrina", "Irina"};
    static const std::array<std::string, 10> otherNames = {
        "Alex", "Ariel", "Cruz", "Dani", "Noa", "Paz", "Ren",
        "Sam", "Sol", "Taylor"};

    std::uniform_int_distribution<std::size_t> distribution(0, 9);
    if (gender == Gender::Male) {
        return maleNames[distribution(rng_)];
    }
    if (gender == Gender::Female) {
        return femaleNames[distribution(rng_)];
    }
    return otherNames[distribution(rng_)];
}

int PatientGenerator::generateRandomAge() {
    std::uniform_int_distribution<int> distribution(6, 100);
    return distribution(rng_);
}

Agegroup PatientGenerator::determineAgeGroup(int age) {
    if (age >= 60) return Agegroup::Older_adult;
    if (age >= 22) return Agegroup::Adult;
    if (age >= 14) return Agegroup::Teen;
    return Agegroup::Child;
}

Gender PatientGenerator::generateRandomGender() {
    std::uniform_int_distribution<int> distribution(0, 2);
    return static_cast<Gender>(distribution(rng_));
}

InjuryType PatientGenerator::generateRandomInjury() {
    std::uniform_int_distribution<int> distribution(0, 3);
    return static_cast<InjuryType>(distribution(rng_));
}

int PatientGenerator::generateRandomSeverity() {
    std::uniform_int_distribution<int> distribution(1, 3);
    return distribution(rng_);
}

Personality PatientGenerator::generateRandomPersonality() {
    std::uniform_int_distribution<int> distribution(0, 2);
    return static_cast<Personality>(distribution(rng_));
}

Priority PatientGenerator::generateRandomPriority() {
    std::uniform_int_distribution<int> distribution(1, 3);
    return static_cast<Priority>(distribution(rng_));
}

} // namespace core
