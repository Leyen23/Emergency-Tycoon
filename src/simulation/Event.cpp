#include "simulation/Event.hpp"

namespace simulation {

std::string toString(EventType type) {
    switch (type) {
    case EventType::Routine: return "Día habitual";
    case EventType::TrafficAccident: return "Accidente múltiple";
    case EventType::UniversityFight: return "Pelea entre universitarios";
    case EventType::DomesticDispute: return "Incidente de violencia de pareja";
    case EventType::AttemptedMurder: return "Intento de homicidio";
    case EventType::PoliceRaid: return "Redada con heridos";
    case EventType::FootballHooligans: return "Altercado entre aficionados de fútbol";
    case EventType::Epidemic: return "Brote epidémico";
    }
    return "Evento desconocido";
}

} // namespace simulation
