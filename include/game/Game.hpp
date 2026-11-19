#pragma once 

#include "simulation/Simulation.hpp"
#include <cstdint>

class Game
{
    public:
        explicit Game(std::uint32_t seed);
        void run();  

    private:
        simulation::Simulation simulation_;
};
