#pragma once

#include "core/Hash.hpp"
#include "simulation/Simulation.hpp"

#ifdef EM_TYCOON_WITH_AUDIO
#include <SFML/Audio.hpp>
#endif
#include <SFML/Graphics.hpp>

#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class GraphicalApp {
public:
    explicit GraphicalApp(std::uint32_t seed);
    int run();

private:
    enum class Screen {
        MainMenu,
        SaveSlots,
        Settings,
        Statistics,
        Game
    };

    struct Settings {
        int resolutionIndex = 0;
        bool fullscreen = false;
    };

    struct SaveSlotInfo {
        bool exists = false;
        bool valid = false;
        int day = 0;
        int shift = 0;
        int reputation = 0;
        double funds = 0.0;
    };

    void loadSettings();
    void saveSettings() const;
    void loadPatientHistory();
    void applyWindowSettings();
    void handleEvent(const sf::Event& event);
    void handleClick(sf::Vector2f position);
    void activateMenuOption(int option);
    void startNewGame();
    void selectSaveSlot(std::size_t slot);
    void deleteSaveSlot(std::size_t slot);
    void refreshSaveSlots();
    void returnToMenu();
    void beginCurrentTurn();
    void resolveCurrentTurn();
    void updateLiveSimulation(float deltaSeconds);
    void startLiveSimulation();
    void resolveLiveTurn();
    void cycleLiveSpeed(int direction);
    void continueAfterDaySummary();
    void drawLiveHospitalScene(float animationTime);
    void drawStretcherSprite(float x, float y);
    void drawAmbulanceSprite(float x, float y, float animationTime);
    void drawEventCard(float animationTime);
    void startAmbientMusic();
    bool saveProgress() const;
    bool hasSavedGame(std::size_t slot) const;

    void draw();
    void drawBackground();
    void drawHeader();
    void drawMainMenu();
    void drawSaveSlots();
    void drawSettings();
    void drawStatistics();
    void drawTeamManagement();
    void drawGame();
    void drawHospitalScene(float animationTime);
    void drawHospitalBuilding(float x, float y);
    void drawDoctorSprite(float x, float y, int level = 1);
    void drawNurseSprite(float x, float y);
    void drawMiniStaffSprite(float x, float y, core::StaffRole role);
    void drawPatientSprite(float x, float y, sf::Color color,
                           float animationTime = 0.f, bool walking = false);
    void drawButton(float x, float y, float width, float height,
                    const std::string& label, bool enabled = true,
                    bool selected = false);
    void drawPixelText(const std::string& text, float x, float y,
                       sf::Color color, unsigned int scale = 1);
    void drawRect(float x, float y, float width, float height,
                  sf::Color color);
    void cycleSupply(int direction);
    void cycleMachine(int direction);
    void cycleDoctorGrade(int direction);
    void cycleStaff(int direction);
    void toggleSelectedStaffDuty();
    void hireSelectedDoctor();
    void upgradeSelectedStaff();
    void upgradeSelectedMachine();
    void buySelectedSupply();
    void recordPatientOutcome(const simulation::PatientCase& patient,
                              const std::string& outcome, int day, int shift);
    void savePatientRecord(int recordKey, int patientId,
                           const std::string& value) const;

    static sf::Color triageColor(core::TriageColor color);
    static std::string eventLabel(simulation::EventType type);

    std::uint32_t seed_;
    sf::RenderWindow window_;
    sf::View logicalView_;
    sf::Clock animationClock_;
#ifdef EM_TYCOON_WITH_AUDIO
    sf::SoundBuffer ambientBuffer_;
    std::unique_ptr<sf::Sound> ambientSound_;
#endif
    Settings settings_;
    Screen screen_ = Screen::MainMenu;
    std::unique_ptr<simulation::Simulation> simulation_;
    std::optional<simulation::TurnPreview> preview_;
    std::optional<simulation::TurnReport> lastReport_;
    std::optional<simulation::TurnReport> liveReport_;
    std::vector<simulation::PatientCase> livePatients_;
    std::vector<simulation::PatientCase> dailyTreatedCases_;
    std::vector<simulation::PatientCase> dailyLostCases_;
    core::HashTable<int, std::string> patientHistory_;
    std::vector<int> patientRecordOrder_;
    simulation::TurnPlan plan_;
    std::filesystem::path savePath_;
    std::filesystem::path settingsPath_;
    std::filesystem::path historyPath_;
    std::array<std::filesystem::path, 3> savePaths_;
    std::array<std::filesystem::path, 3> historyPaths_;
    std::array<SaveSlotInfo, 3> saveSlots_{};
    std::optional<std::size_t> confirmDeleteSlot_;
    int menuSelection_ = 0;
    std::size_t selectedSaveSlot_ = 0;
    int settingsSelection_ = 0;
    int selectedSupply_ = 0;
    int selectedMachine_ = 0;
    int selectedDoctorGrade_ = 0;
    std::size_t selectedStaffIndex_ = 0;
    int statisticsPage_ = 0;
    bool gameFinished_ = false;
    bool liveMode_ = false;
    bool liveRunning_ = false;
    bool livePaused_ = false;
    int liveSpeedIndex_ = 1;
    float liveElapsed_ = 0.f;
    std::size_t liveArrivalStartIndex_ = 0;
    bool showingDaySummary_ = false;
    bool showingTeamPanel_ = false;
    int teamPage_ = 0;
    bool showingEventCard_ = false;
    float eventCardElapsed_ = 0.f;
    float daySummaryElapsed_ = 0.f;
    int summaryDay_ = 0;
    int dailyArrivals_ = 0;
    int dailyTreated_ = 0;
    int dailyWaiting_ = 0;
    int dailyRejected_ = 0;
    int dailyLost_ = 0;
    double dailyIncome_ = 0.0;
    double dailyExpenses_ = 0.0;
    double pendingManagementExpenses_ = 0.0;
    std::string notice_;
};
