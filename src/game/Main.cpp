#include "game/Game.hpp"

#ifdef EM_TYCOON_WITH_SFML
#include "game/GraphicalApp.hpp"
#endif

#include <cstdint>
#include <exception>
#include <iostream>
#include <random>
#include <string>

int main(int argc, char* argv[]) {
    try {
        std::uint32_t seed = std::random_device{}();
        bool useTerminal = false;
        bool hasSeed = false;

        for (int index = 1; index < argc; ++index) {
            const std::string argument = argv[index];
            if (argument == "--terminal") {
                useTerminal = true;
                continue;
            }
            if (hasSeed) {
                std::cerr << "Uso: emergency_tycoon [semilla] [--terminal]\n";
                return 1;
            }
            try {
                seed = static_cast<std::uint32_t>(std::stoul(argument));
                hasSeed = true;
            } catch (const std::exception&) {
                std::cerr << "Argumento inválido. Uso: emergency_tycoon [semilla] [--terminal]\n";
                return 1;
            }
        }

#ifndef EM_TYCOON_WITH_SFML
        (void)useTerminal;
#endif

#ifdef EM_TYCOON_WITH_SFML
        if (!useTerminal) {
            GraphicalApp app(seed);
            return app.run();
        }
#endif

        Game game(seed);
        game.run();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Emergency Tycoon no pudo continuar: " << error.what()
                  << '\n';
        return 1;
    } catch (...) {
        std::cerr << "Emergency Tycoon encontró un error inesperado.\n";
        return 1;
    }
}
