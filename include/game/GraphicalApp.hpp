#pragma once

#include "simulation/Simulation.hpp"

#include <SFML/Graphics.hpp>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>

class GraphicalApp {
public:
    explicit GraphicalApp(std::uint32_t seed);
    int run();

private:
    enum class Screen {
        MainMenu,
        Settings,
        Game
    };

    struct Settings {
        int resolutionIndex = 0;
        bool fullscreen = false;
    };

    void loadSettings();
    void saveSettings() const;
    void applyWindowSettings();
    void handleEvent(const sf::Event& event);
    void handleClick(sf::Vector2f position);
    void activateMenuOption(int option);
    void startNewGame();
    void continueGame();
    void returnToMenu();
    void beginCurrentTurn();
    void resolveCurrentTurn();
    bool saveProgress() const;
    bool hasSavedGame() const;

    void draw();
    void drawBackground();
    void drawHeader();
    void drawMainMenu();
    void drawSettings();
    void drawGame();
    void drawHospitalBuilding(float x, float y);
    void drawDoctorSprite(float x, float y, int level = 1);
    void drawNurseSprite(float x, float y);
    void drawButton(float x, float y, float width, float height,
                    const std::string& label, bool enabled = true,
                    bool selected = false);
    void drawPixelText(const std::string& text, float x, float y,
                       sf::Color color, unsigned int scale = 1);
    void drawRect(float x, float y, float width, float height,
                  sf::Color color);
    void movePatientSelection(int direction);
    int selectedPatientId() const;

    static sf::Color triageColor(core::TriageColor color);
    static std::string eventLabel(simulation::EventType type);

    std::uint32_t seed_;
    sf::RenderWindow window_;
    sf::View logicalView_;
    Settings settings_;
    Screen screen_ = Screen::MainMenu;
    std::unique_ptr<simulation::Simulation> simulation_;
    std::optional<simulation::TurnPreview> preview_;
    std::optional<simulation::TurnReport> lastReport_;
    simulation::TurnPlan plan_;
    std::filesystem::path savePath_;
    std::filesystem::path settingsPath_;
    int menuSelection_ = 0;
    int settingsSelection_ = 0;
    int selectedPatientIndex_ = 0;
    int patientScroll_ = 0;
    bool gameFinished_ = false;
    std::string notice_;
};
