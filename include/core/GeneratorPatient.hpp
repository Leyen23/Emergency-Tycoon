#pragma once
#include "core/Patient.hpp"
#include "core/Symptoms.hpp"
#include <random>
#include <cstdint>
#include <string>

namespace core 
{

class PatientGenerator 
        {
public:

    PatientGenerator();
    explicit PatientGenerator(std::uint32_t seed);
    Patient generatePatient();
    Patient generatePatient(InjuryType primaryInjury);
    std::string getEngineState() const;
    int getNextId() const;
    bool restoreState(const std::string& engineState, int nextId);

private:
    std::mt19937 rng_; // Motor de números aleatorios
    int nextId_ = 1;

    // Helpers para generar atributos aleatorios
    std::string generateRandomName(Gender gender);
    int generateRandomAge();
    Agegroup determineAgeGroup(int age);
    Gender generateRandomGender();
    InjuryType generateRandomInjury();
    int generateRandomSeverity();
    Personality generateRandomPersonality();
    Priority generateRandomPriority();
    Patient generatePatientImpl(bool forcePrimaryInjury, InjuryType primaryInjury);
    };

} 
