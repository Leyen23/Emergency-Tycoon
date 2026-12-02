#include "game/GraphicalApp.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string_view>
#include <vector>

namespace {

constexpr float canvasWidth = 320.f;
constexpr float canvasHeight = 180.f;
constexpr float patientIntakeDuration = 9.5f;
constexpr float treatmentAnimationDuration = 8.5f;
constexpr std::array<float, 3> liveSpeeds = {0.5f, 1.f, 2.f};
constexpr std::array<unsigned int, 4> windowScales = {3, 4, 5, 6};
constexpr std::array<std::string_view, 4> windowLabels = {
    "960 X 540", "1280 X 720", "1600 X 900", "1920 X 1080"};
constexpr std::array<core::SupplyType, 9> supplyTypes = {
    core::SupplyType::Medicankit_Big, core::SupplyType::Medicalkit_little,
    core::SupplyType::Bandage, core::SupplyType::burn_kit,
    core::SupplyType::Bloodbag, core::SupplyType::Antibiotic,
    core::SupplyType::Paracetamol, core::SupplyType::oxygen,
    core::SupplyType::alcohol};
constexpr std::array<std::string_view, 9> supplyLabels = {
    "BOTIQUIN AVANZADO", "BOTIQUIN BASICO", "VENDAJES", "KIT QUEMADURAS",
    "BOLSAS SANGRE", "ANTIBIOTICOS", "ANALGESICOS", "OXIGENO", "ALCOHOL"};
constexpr std::array<core::MachineType, 3> machineTypes = {
    core::MachineType::Xray, core::MachineType::Respirator,
    core::MachineType::blood_analyzer};
constexpr std::array<std::string_view, 3> machineLabels = {
    "RAYOS X", "RESPIRADOR", "ANALIZADOR"};
constexpr std::array<core::StaffGrade, 3> doctorGrades = {
    core::StaffGrade::Junior, core::StaffGrade::Experienced,
    core::StaffGrade::Expert};
constexpr std::array<std::string_view, 3> doctorGradeLabels = {
    "CONTRATAR MEDICO JR", "CONTRATAR MEDICO SR", "CONTRATAR MEDICO EXP"};
constexpr std::array<std::string_view, 8> doctorNames = {
    "LUCIA VEGA", "MATEO RUIZ", "ANA SOLIS", "DIEGO CRUZ",
    "ELENA MORA", "NOAH REYES", "MARTA LEON", "IVAN TORRES"};
constexpr std::array<std::string_view, 8> nurseNames = {
    "SARA VEGA", "PABLO LUNA", "IRENE RIOS", "MARIO SOLIS",
    "INES CRUZ", "RAUL MORA", "ALMA REYES", "GAEL TORRES"};

const sf::Color navy(20, 32, 39);
const sf::Color navyLight(31, 49, 54);
const sf::Color panel(35, 51, 54);
const sf::Color panelHighlight(55, 74, 67);
const sf::Color red(219, 45, 55);
const sf::Color redDark(132, 31, 42);
const sf::Color white(241, 244, 238);
const sf::Color pale(216, 216, 197);
const sf::Color disabled(104, 119, 127);
const sf::Color doctorBlue(47, 117, 218);
const sf::Color doctorLevelBlue(20, 61, 142);
const sf::Color nurseSkyBlue(93, 194, 244);
const sf::Color skin(238, 183, 137);

std::string staffDisplayName(const core::StaffMember& member) {
    const std::size_t index =
        static_cast<std::size_t>(std::max(0, member.getId() - 1)) %
        doctorNames.size();
    const std::string prefix =
        member.getRole() == core::StaffRole::Doctor ? "DR. " : "ENF. ";
    const std::string_view name =
        member.getRole() == core::StaffRole::Doctor ? doctorNames[index]
                                                    : nurseNames[index];
    return prefix + std::string(name);
}

std::array<std::uint8_t, 7> glyph(char character) {
    switch (static_cast<char>(std::toupper(static_cast<unsigned char>(character)))) {
    case 'A': return {14, 17, 17, 31, 17, 17, 17};
    case 'B': return {30, 17, 17, 30, 17, 17, 30};
    case 'C': return {14, 17, 16, 16, 16, 17, 14};
    case 'D': return {30, 17, 17, 17, 17, 17, 30};
    case 'E': return {31, 16, 16, 30, 16, 16, 31};
    case 'F': return {31, 16, 16, 30, 16, 16, 16};
    case 'G': return {14, 17, 16, 23, 17, 17, 15};
    case 'H': return {17, 17, 17, 31, 17, 17, 17};
    case 'I': return {14, 4, 4, 4, 4, 4, 14};
    case 'J': return {7, 2, 2, 2, 2, 18, 12};
    case 'K': return {17, 18, 20, 24, 20, 18, 17};
    case 'L': return {16, 16, 16, 16, 16, 16, 31};
    case 'M': return {17, 27, 21, 21, 17, 17, 17};
    case 'N': return {17, 25, 25, 21, 19, 19, 17};
    case 'O': return {14, 17, 17, 17, 17, 17, 14};
    case 'P': return {30, 17, 17, 30, 16, 16, 16};
    case 'Q': return {14, 17, 17, 17, 21, 18, 13};
    case 'R': return {30, 17, 17, 30, 20, 18, 17};
    case 'S': return {15, 16, 16, 14, 1, 1, 30};
    case 'T': return {31, 4, 4, 4, 4, 4, 4};
    case 'U': return {17, 17, 17, 17, 17, 17, 14};
    case 'V': return {17, 17, 17, 17, 17, 10, 4};
    case 'W': return {17, 17, 17, 21, 21, 21, 10};
    case 'X': return {17, 17, 10, 4, 10, 17, 17};
    case 'Y': return {17, 17, 10, 4, 4, 4, 4};
    case 'Z': return {31, 1, 2, 4, 8, 16, 31};
    case '0': return {14, 17, 19, 21, 25, 17, 14};
    case '1': return {4, 12, 4, 4, 4, 4, 14};
    case '2': return {14, 17, 1, 2, 4, 8, 31};
    case '3': return {30, 1, 1, 14, 1, 1, 30};
    case '4': return {2, 6, 10, 18, 31, 2, 2};
    case '5': return {31, 16, 16, 30, 1, 1, 30};
    case '6': return {14, 16, 16, 30, 17, 17, 14};
    case '7': return {31, 1, 2, 4, 8, 8, 8};
    case '8': return {14, 17, 17, 14, 17, 17, 14};
    case '9': return {14, 17, 17, 15, 1, 1, 14};
    case ':': return {0, 4, 4, 0, 4, 4, 0};
    case '.': return {0, 0, 0, 0, 0, 12, 12};
    case ',': return {0, 0, 0, 0, 4, 4, 8};
    case '/': return {1, 1, 2, 4, 8, 16, 16};
    case '%': return {17, 2, 4, 8, 16, 17, 0};
    case '-': return {0, 0, 0, 31, 0, 0, 0};
    case '+': return {0, 4, 4, 31, 4, 4, 0};
    case '#': return {10, 31, 10, 10, 31, 10, 0};
    case '[': return {14, 8, 8, 8, 8, 8, 14};
    case ']': return {14, 2, 2, 2, 2, 2, 14};
    case '<': return {2, 4, 8, 16, 8, 4, 2};
    case '>': return {8, 4, 2, 1, 2, 4, 8};
    case '!': return {4, 4, 4, 4, 4, 0, 4};
    case '?': return {14, 17, 1, 2, 4, 0, 4};
    case ' ':
    default: return {0, 0, 0, 0, 0, 0, 0};
    }
}

bool contains(float x, float y, float left, float top, float width,
              float height) {
    return x >= left && y >= top && x < left + width && y < top + height;
}

} // namespace

GraphicalApp::GraphicalApp(std::uint32_t seed)
    : seed_(seed), logicalView_(sf::FloatRect({0.f, 0.f},
      {canvasWidth, canvasHeight})),
      savePath_("out/emergency_tycoon.save"),
      settingsPath_("out/settings.cfg"),
      historyPath_("out/hospital_records.log") {
    loadSettings();
    savePaths_ = {savePath_, std::filesystem::path("out/emergency_tycoon_slot_2.save"),
                  std::filesystem::path("out/emergency_tycoon_slot_3.save")};
    historyPaths_ = {
        historyPath_, std::filesystem::path("out/hospital_records_slot_2.log"),
        std::filesystem::path("out/hospital_records_slot_3.log")};
    loadPatientHistory();
    applyWindowSettings();
    startAmbientMusic();
}

int GraphicalApp::run() {
    sf::Clock frameClock;
    while (window_.isOpen()) {
        try {
            while (const std::optional<sf::Event> event = window_.pollEvent()) {
                handleEvent(*event);
            }
            if (!window_.isOpen()) break;
            updateLiveSimulation(frameClock.restart().asSeconds());
            draw();
        } catch (const std::exception& error) {
            std::cerr << "Error en la interfaz/simulacion: " << error.what()
                      << '\n';
            window_.close();
            return 1;
        } catch (...) {
            std::cerr << "Error inesperado en la interfaz/simulacion.\n";
            window_.close();
            return 1;
        }
    }
    return 0;
}

void GraphicalApp::loadSettings() {
    std::ifstream input(settingsPath_);
    if (input) {
        int resolution = 0;
        bool fullscreen = false;
        if (input >> resolution >> fullscreen && resolution >= 0 && resolution < 4) {
            settings_.resolutionIndex = resolution;
            settings_.fullscreen = fullscreen;
        }
    }
}

void GraphicalApp::saveSettings() const {
    std::error_code error;
    std::filesystem::create_directories(settingsPath_.parent_path(), error);
    std::ofstream output(settingsPath_, std::ios::trunc);
    if (output) output << settings_.resolutionIndex << ' ' << settings_.fullscreen << '\n';
}

void GraphicalApp::loadPatientHistory() {
    patientHistory_.clear();
    patientRecordOrder_.clear();
    std::ifstream input(historyPath_);
    int recordKey = 0;
    int patientId = 0;
    std::string name;
    std::string outcome;
    std::string triage;
    std::string injuries;
    int day = 0;
    int shift = 0;
    while (input >> recordKey >> patientId >> std::quoted(name) >>
           std::quoted(outcome) >> day >> shift >> std::quoted(triage) >>
           std::quoted(injuries)) {
        std::ostringstream value;
        value << std::quoted(name) << ' ' << std::quoted(outcome) << ' ' << day
              << ' ' << shift << ' ' << std::quoted(triage) << ' '
              << std::quoted(injuries) << ' ' << patientId;
        patientHistory_.insert(recordKey, value.str());
        patientRecordOrder_.push_back(recordKey);
    }
}

void GraphicalApp::applyWindowSettings() {
    const unsigned int scale = windowScales[settings_.resolutionIndex];
    const sf::VideoMode windowedMode(
        {static_cast<unsigned int>(canvasWidth) * scale,
         static_cast<unsigned int>(canvasHeight) * scale});
    const std::string title = "Emergency Tycoon - Hospital Management";
    if (settings_.fullscreen) {
        window_.create(sf::VideoMode::getDesktopMode(), title, sf::Style::None,
                       sf::State::Fullscreen);
    } else {
        window_.create(windowedMode, title,
                       sf::Style::Titlebar | sf::Style::Close,
                       sf::State::Windowed);
        const sf::Vector2u desktopSize = sf::VideoMode::getDesktopMode().size;
        const sf::Vector2u windowSize = window_.getSize();
        window_.setPosition({
            std::max(0, (static_cast<int>(desktopSize.x) -
                         static_cast<int>(windowSize.x)) / 2),
            std::max(0, (static_cast<int>(desktopSize.y) -
                         static_cast<int>(windowSize.y)) / 2)});
    }
    window_.setView(logicalView_);
    window_.setFramerateLimit(60);
}

void GraphicalApp::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window_.close();
        return;
    }
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            if (screen_ == Screen::Game && showingTeamPanel_) {
                showingTeamPanel_ = false;
            } else if (screen_ == Screen::Game) returnToMenu();
            else if (screen_ == Screen::SaveSlots) {
                confirmDeleteSlot_.reset();
                screen_ = Screen::MainMenu;
            } else if (screen_ == Screen::Settings ||
                     screen_ == Screen::Statistics) {
                screen_ = Screen::MainMenu;
            }
            else window_.close();
            return;
        }
        if (screen_ == Screen::MainMenu) {
            if (key->code == sf::Keyboard::Key::Up) {
                menuSelection_ = (menuSelection_ + 3) % 4;
            } else if (key->code == sf::Keyboard::Key::Down) {
                menuSelection_ = (menuSelection_ + 1) % 4;
            } else if (key->code == sf::Keyboard::Key::Enter) {
                activateMenuOption(menuSelection_);
            }
        } else if (screen_ == Screen::SaveSlots) {
            if (key->code == sf::Keyboard::Key::Up) {
                selectedSaveSlot_ =
                    selectedSaveSlot_ == 0 ? 2 : selectedSaveSlot_ - 1;
            } else if (key->code == sf::Keyboard::Key::Down) {
                selectedSaveSlot_ = (selectedSaveSlot_ + 1) % 3;
            } else if (key->code == sf::Keyboard::Key::Enter) {
                selectSaveSlot(selectedSaveSlot_);
            }
        } else if (screen_ == Screen::Statistics) {
            const int pageCount =
                static_cast<int>((patientRecordOrder_.size() + 2) / 3);
            if (key->code == sf::Keyboard::Key::Left) {
                statisticsPage_ = std::max(0, statisticsPage_ - 1);
            } else if (key->code == sf::Keyboard::Key::Right) {
                statisticsPage_ =
                    std::min(std::max(0, pageCount - 1), statisticsPage_ + 1);
            } else if (key->code == sf::Keyboard::Key::Enter) {
                screen_ = Screen::MainMenu;
            }
        } else if (screen_ == Screen::Settings) {
            if (key->code == sf::Keyboard::Key::Left ||
                key->code == sf::Keyboard::Key::Right) {
                if (settingsSelection_ == 0) {
                    const int direction = key->code == sf::Keyboard::Key::Left ? -1 : 1;
                    settings_.resolutionIndex =
                        (settings_.resolutionIndex + direction + 4) % 4;
                    saveSettings();
                    applyWindowSettings();
                }
            } else if (key->code == sf::Keyboard::Key::Up ||
                       key->code == sf::Keyboard::Key::Down) {
                settingsSelection_ = (settingsSelection_ + 1) % 3;
            } else if (key->code == sf::Keyboard::Key::Enter) {
                if (settingsSelection_ == 1) {
                    settings_.fullscreen = !settings_.fullscreen;
                    saveSettings();
                    applyWindowSettings();
                } else if (settingsSelection_ == 2) {
                    screen_ = Screen::MainMenu;
                }
            }
        } else if (screen_ == Screen::Game) {
            if (liveRunning_ && showingTeamPanel_) {
                if (key->code == sf::Keyboard::Key::Enter ||
                    key->code == sf::Keyboard::Key::Space) {
                    showingTeamPanel_ = false;
                } else if (key->code == sf::Keyboard::Key::Left) {
                    teamPage_ = std::max(0, teamPage_ - 1);
                } else if (key->code == sf::Keyboard::Key::Right) {
                    const int pageCount = static_cast<int>(
                        (simulation_->getStaff().size() + 4) / 5);
                    teamPage_ = std::min(std::max(0, pageCount - 1),
                                         teamPage_ + 1);
                }
            } else if (liveRunning_ && showingEventCard_ &&
                       (key->code == sf::Keyboard::Key::Enter ||
                        key->code == sf::Keyboard::Key::Space)) {
                showingEventCard_ = false;
            } else if (liveRunning_ && (key->code == sf::Keyboard::Key::Space ||
                                 key->code == sf::Keyboard::Key::Enter)) {
                if (showingDaySummary_) continueAfterDaySummary();
                else livePaused_ = !livePaused_;
            } else if (liveRunning_ && key->code == sf::Keyboard::Key::Left) {
                cycleLiveSpeed(-1);
            } else if (liveRunning_ && key->code == sf::Keyboard::Key::Right) {
                cycleLiveSpeed(1);
            } else if (liveRunning_) {
                return;
            } else if (key->code == sf::Keyboard::Key::Left) cycleSupply(-1);
            else if (key->code == sf::Keyboard::Key::Right) cycleSupply(1);
            else if (key->code == sf::Keyboard::Key::Up) cycleDoctorGrade(1);
            else if (key->code == sf::Keyboard::Key::Down) cycleMachine(1);
            else if (key->code == sf::Keyboard::Key::Enter ||
                     key->code == sf::Keyboard::Key::Space) {
                if (liveMode_) startLiveSimulation();
                else resolveCurrentTurn();
            }
        }
    }
    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouse->button == sf::Mouse::Button::Left) {
            handleClick(window_.mapPixelToCoords(mouse->position));
        }
    }
}

void GraphicalApp::handleClick(sf::Vector2f position) {
    const float x = position.x;
    const float y = position.y;
    if (screen_ == Screen::MainMenu) {
        if (contains(x, y, 145, 57, 150, 18)) activateMenuOption(0);
        else if (contains(x, y, 145, 86, 150, 12)) activateMenuOption(1);
        else if (contains(x, y, 145, 108, 150, 12)) activateMenuOption(2);
        else if (contains(x, y, 145, 130, 150, 12)) activateMenuOption(3);
        return;
    }
    if (screen_ == Screen::SaveSlots) {
        for (std::size_t slot = 0; slot < saveSlots_.size(); ++slot) {
            const float rowY = 68.f + static_cast<float>(slot) * 29.f;
            if (contains(x, y, 164, rowY + 5, 63, 16) ||
                contains(x, y, 14, rowY, 145, 29)) {
                selectedSaveSlot_ = slot;
                selectSaveSlot(slot);
                return;
            }
            if (contains(x, y, 233, rowY + 5, 70, 16)) {
                if (confirmDeleteSlot_ == slot) deleteSaveSlot(slot);
                else confirmDeleteSlot_ = slot;
                return;
            }
        }
        if (contains(x, y, 222, 157, 82, 13)) {
            confirmDeleteSlot_.reset();
            screen_ = Screen::MainMenu;
        }
        return;
    }
    if (screen_ == Screen::Statistics) {
        const int pageCount =
            static_cast<int>((patientRecordOrder_.size() + 2) / 3);
        if (contains(x, y, 8, 150, 78, 12)) {
            statisticsPage_ = std::max(0, statisticsPage_ - 1);
        } else if (contains(x, y, 92, 150, 78, 12)) {
            statisticsPage_ =
                std::min(std::max(0, pageCount - 1), statisticsPage_ + 1);
        } else if (contains(x, y, 234, 150, 78, 12) ||
                   contains(x, y, 105, 164, 110, 12)) {
            screen_ = Screen::MainMenu;
        }
        return;
    }
    if (screen_ == Screen::Settings) {
        if (contains(x, y, 88, 75, 24, 12) || contains(x, y, 214, 75, 24, 12)) {
            const int direction = x < 150 ? -1 : 1;
            settings_.resolutionIndex =
                (settings_.resolutionIndex + direction + 4) % 4;
            settingsSelection_ = 0;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 94, 102, 152, 12)) {
            settingsSelection_ = 1;
            settings_.fullscreen = !settings_.fullscreen;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 105, 132, 110, 12)) {
            screen_ = Screen::MainMenu;
        }
        return;
    }
    if (screen_ != Screen::Game) return;
    if (gameFinished_ && !showingDaySummary_) {
        if (contains(x, y, 90, 133, 140, 18)) returnToMenu();
        return;
    }
    if (liveRunning_) {
        if (showingEventCard_) {
            showingEventCard_ = false;
            return;
        }
        if (showingTeamPanel_) {
            if (contains(x, y, 223, 32, 43, 14)) {
                cycleLiveSpeed(1);
            } else if (contains(x, y, 273, 32, 39, 14) ||
                       contains(x, y, 236, 149, 73, 12)) {
                showingTeamPanel_ = false;
            } else if (contains(x, y, 10, 149, 68, 12)) {
                teamPage_ = std::max(0, teamPage_ - 1);
            } else if (contains(x, y, 115, 149, 68, 12)) {
                const int pageCount = static_cast<int>(
                    (simulation_->getStaff().size() + 4) / 5);
                teamPage_ = std::min(std::max(0, pageCount - 1),
                                     teamPage_ + 1);
            } else {
                const std::size_t first =
                    static_cast<std::size_t>(teamPage_) * 5;
                for (std::size_t row = 0; row < 5; ++row) {
                    const std::size_t staffIndex = first + row;
                    if (staffIndex >= simulation_->getStaff().size()) break;
                    const float rowY = 68.f + static_cast<float>(row) * 16.f;
                    if (contains(x, y, 207, rowY, 59, 13)) {
                        selectedStaffIndex_ = staffIndex;
                        toggleSelectedStaffDuty();
                        break;
                    }
                    if (contains(x, y, 270, rowY, 39, 13)) {
                        selectedStaffIndex_ = staffIndex;
                        upgradeSelectedStaff();
                        break;
                    }
                }
            }
            return;
        }
        if (contains(x, y, 223, 32, 43, 14)) {
            cycleLiveSpeed(1);
        } else if (contains(x, y, 273, 32, 39, 14)) {
            if (showingDaySummary_) continueAfterDaySummary();
            else livePaused_ = !livePaused_;
        } else if (showingDaySummary_) {
            if (gameFinished_ && contains(x, y, 102, 136, 116, 12)) {
                continueAfterDaySummary();
            } else if (contains(x, y, 8, 108, 11, 11)) cycleStaff(-1);
            else if (contains(x, y, 21, 108, 145, 11)) cycleStaff(1);
            else if (contains(x, y, 167, 108, 11, 11)) cycleStaff(1);
            else if (contains(x, y, 180, 108, 68, 11)) upgradeSelectedStaff();
            else if (contains(x, y, 252, 108, 60, 11))
                toggleSelectedStaffDuty();
            else if (contains(x, y, 8, 121, 11, 11)) cycleDoctorGrade(-1);
            else if (contains(x, y, 21, 121, 180, 11)) hireSelectedDoctor();
            else if (contains(x, y, 204, 121, 11, 11)) cycleDoctorGrade(1);
            else if (contains(x, y, 8, 134, 11, 11)) cycleMachine(-1);
            else if (contains(x, y, 21, 134, 163, 11)) cycleMachine(1);
            else if (contains(x, y, 187, 134, 11, 11)) cycleMachine(1);
            else if (contains(x, y, 204, 134, 108, 11))
                upgradeSelectedMachine();
            else if (contains(x, y, 8, 147, 11, 11)) cycleSupply(-1);
            else if (contains(x, y, 21, 147, 187, 11)) cycleSupply(1);
            else if (contains(x, y, 211, 147, 11, 11)) cycleSupply(1);
            else if (contains(x, y, 228, 147, 84, 11)) buySelectedSupply();
            else if (contains(x, y, 239, 163, 73, 13)) {
                showingTeamPanel_ = true;
                teamPage_ = 0;
            }
        }
        return;
    }
    if (contains(x, y, 8, 118, 11, 11)) {
        cycleDoctorGrade(-1);
    } else if (contains(x, y, 21, 118, 180, 11)) {
        hireSelectedDoctor();
    } else if (contains(x, y, 204, 118, 11, 11)) {
        cycleDoctorGrade(1);
    } else if (contains(x, y, 224, 118, 88, 11)) {
        if (liveMode_) startLiveSimulation();
        else resolveCurrentTurn();
    } else if (contains(x, y, 8, 137, 11, 11)) {
        cycleMachine(-1);
    } else if (contains(x, y, 21, 137, 163, 11)) {
        cycleMachine(1);
    } else if (contains(x, y, 187, 137, 11, 11)) {
        cycleMachine(1);
    } else if (contains(x, y, 204, 137, 108, 11)) {
        upgradeSelectedMachine();
    } else if (contains(x, y, 8, 156, 11, 11)) {
        cycleSupply(-1);
    } else if (contains(x, y, 21, 156, 187, 11)) {
        cycleSupply(1);
    } else if (contains(x, y, 211, 156, 11, 11)) {
        cycleSupply(1);
    } else if (contains(x, y, 228, 156, 84, 11)) {
        buySelectedSupply();
    }
}

void GraphicalApp::activateMenuOption(int option) {
    switch (option) {
    case 0:
        refreshSaveSlots();
        confirmDeleteSlot_.reset();
        screen_ = Screen::SaveSlots;
        break;
    case 1: screen_ = Screen::Settings; settingsSelection_ = 0; break;
    case 2: screen_ = Screen::Statistics; statisticsPage_ = 0; break;
    case 3: window_.close(); break;
    default: break;
    }
}

void GraphicalApp::selectSaveSlot(std::size_t slot) {
    if (slot >= savePaths_.size()) return;
    selectedSaveSlot_ = slot;
    savePath_ = savePaths_[slot];
    confirmDeleteSlot_.reset();

    if (!saveSlots_[slot].exists) {
        historyPath_ = historyPaths_[slot];
        loadPatientHistory();
        startNewGame();
        return;
    }
    if (!saveSlots_[slot].valid) {
        notice_ = "RANURA DANADA; BORRALA PARA REUTILIZAR";
        return;
    }

    auto loaded = std::make_unique<simulation::Simulation>(seed_);
    std::ifstream input(savePath_);
    if (!input || !loaded->load(input)) {
        notice_ = "NO SE PUDO CARGAR ESTA RANURA";
        refreshSaveSlots();
        return;
    }
    historyPath_ = historyPaths_[slot];
    loadPatientHistory();
    simulation_ = std::move(loaded);
    gameFinished_ = simulation_->isGameOver();
    preview_.reset();
    lastReport_.reset();
    liveReport_.reset();
    livePatients_.clear();
    dailyTreatedCases_.clear();
    dailyLostCases_.clear();
    plan_ = {};
    liveMode_ = true;
    liveRunning_ = false;
    livePaused_ = false;
    showingDaySummary_ = false;
    showingTeamPanel_ = false;
    showingEventCard_ = false;
    eventCardElapsed_ = 0.f;
    liveElapsed_ = 0.f;
    daySummaryElapsed_ = 0.f;
    dailyArrivals_ = 0;
    dailyTreated_ = 0;
    dailyWaiting_ = 0;
    dailyRejected_ = 0;
    dailyLost_ = 0;
    dailyIncome_ = 0.0;
    dailyExpenses_ = 0.0;
    pendingManagementExpenses_ = 0.0;
    notice_.clear();
    screen_ = Screen::Game;
}

void GraphicalApp::deleteSaveSlot(std::size_t slot) {
    if (slot >= savePaths_.size() || !hasSavedGame(slot)) {
        confirmDeleteSlot_.reset();
        return;
    }
    std::error_code error;
    const bool removed = std::filesystem::remove(savePaths_[slot], error);
    std::error_code historyError;
    std::filesystem::remove(historyPaths_[slot], historyError);
    confirmDeleteSlot_.reset();
    notice_ = removed && !error ? "RANURA BORRADA"
                                : "NO SE PUDO BORRAR LA RANURA";
    if (removed && !error && selectedSaveSlot_ == slot) {
        historyPath_ = historyPaths_[slot];
        loadPatientHistory();
    }
    refreshSaveSlots();
}

void GraphicalApp::refreshSaveSlots() {
    for (std::size_t slot = 0; slot < savePaths_.size(); ++slot) {
        SaveSlotInfo info;
        info.exists = hasSavedGame(slot);
        if (info.exists) {
            std::ifstream input(savePaths_[slot]);
            simulation::Simulation saved(seed_);
            info.valid = input && saved.load(input);
            if (info.valid) {
                info.day = saved.getDay();
                info.shift = saved.getShift();
                info.reputation = saved.getReputation();
                info.funds = saved.getFunds();
            }
        }
        saveSlots_[slot] = info;
    }
}

void GraphicalApp::startNewGame() {
    simulation_ = std::make_unique<simulation::Simulation>(seed_);
    preview_.reset();
    lastReport_.reset();
    plan_ = {};
    gameFinished_ = false;
    liveMode_ = true;
    liveRunning_ = false;
    livePaused_ = false;
    liveSpeedIndex_ = 1;
    liveReport_.reset();
    livePatients_.clear();
    dailyTreatedCases_.clear();
    dailyLostCases_.clear();
    liveElapsed_ = 0.f;
    showingDaySummary_ = false;
    showingTeamPanel_ = false;
    teamPage_ = 0;
    showingEventCard_ = false;
    eventCardElapsed_ = 0.f;
    daySummaryElapsed_ = 0.f;
    summaryDay_ = 0;
    dailyArrivals_ = 0;
    dailyTreated_ = 0;
    dailyWaiting_ = 0;
    dailyRejected_ = 0;
    dailyLost_ = 0;
    dailyIncome_ = 0.0;
    dailyExpenses_ = 0.0;
    pendingManagementExpenses_ = 0.0;
    notice_.clear();
    saveProgress();
    screen_ = Screen::Game;
}

void GraphicalApp::returnToMenu() {
    screen_ = Screen::MainMenu;
    liveMode_ = false;
    liveRunning_ = false;
    livePaused_ = false;
    showingDaySummary_ = false;
    showingTeamPanel_ = false;
    showingEventCard_ = false;
    notice_ = simulation_ && !gameFinished_
                  ? "PARTIDA EN PAUSA - CARGA SU RANURA DESDE JUGAR"
                  : std::string{};
}

void GraphicalApp::beginCurrentTurn() {
    if (!simulation_ || simulation_->isTurnPrepared() || simulation_->isGameOver()) {
        return;
    }
    preview_ = simulation_->beginTurn();
    plan_ = {};
    showingEventCard_ = preview_->shift == 1;
    eventCardElapsed_ = 0.f;
    liveArrivalStartIndex_ =
        preview_->patients.size() -
        std::min(preview_->patients.size(),
                 static_cast<std::size_t>(preview_->newArrivals));
}

void GraphicalApp::resolveCurrentTurn() {
    if (!simulation_ || !preview_ || gameFinished_) return;
    lastReport_ = simulation_->resolveTurn(plan_);
    preview_.reset();
    plan_ = {};
    if (simulation_->isGameOver()) {
        gameFinished_ = true;
        std::error_code ignored;
        std::filesystem::remove(savePath_, ignored);
        notice_ = "EL HOSPITAL CERRO POR PERDER TODA SU REPUTACION";
        return;
    }
    if (!saveProgress()) {
        notice_ = "NO SE PUDO GUARDAR; REVISA PERMISOS DE LA CARPETA OUT";
    }
    beginCurrentTurn();
}

bool GraphicalApp::saveProgress() const {
    if (!simulation_) return false;
    std::error_code error;
    std::filesystem::create_directories(savePath_.parent_path(), error);
    if (error) return false;
    const std::filesystem::path temporary = savePath_.string() + ".tmp";
    {
        std::ofstream output(temporary, std::ios::trunc);
        if (!output || !simulation_->save(output)) return false;
    }
    std::filesystem::rename(temporary, savePath_, error);
    if (error) {
        std::filesystem::remove(savePath_, error);
        error.clear();
        std::filesystem::rename(temporary, savePath_, error);
    }
    return !error;
}

bool GraphicalApp::hasSavedGame(std::size_t slot) const {
    if (slot >= savePaths_.size()) return false;
    std::error_code error;
    return std::filesystem::exists(savePaths_[slot], error) && !error;
}

void GraphicalApp::draw() {
    window_.clear(navy);
    drawBackground();
    drawHeader();
    switch (screen_) {
        case Screen::MainMenu: drawMainMenu(); break;
        case Screen::SaveSlots: drawSaveSlots(); break;
        case Screen::Settings: drawSettings(); break;
        case Screen::Statistics: drawStatistics(); break;
        case Screen::Game: drawGame(); break;
    }
    window_.display();
}

void GraphicalApp::drawBackground() {
    drawRect(0, 0, canvasWidth, canvasHeight, navy);
    const float pulse = 0.5f + 0.5f * std::sin(animationClock_.getElapsedTime().asSeconds() * 2.f);
    const sf::Color glow(static_cast<std::uint8_t>(10 + pulse * 8),
                         static_cast<std::uint8_t>(26 + pulse * 12),
                         static_cast<std::uint8_t>(43 + pulse * 14));
    for (int x = 0; x < static_cast<int>(canvasWidth); x += 16) {
        drawRect(static_cast<float>(x), 28, 1, canvasHeight - 28,
                 glow);
    }
    for (int y = 28; y < static_cast<int>(canvasHeight); y += 16) {
        drawRect(0, static_cast<float>(y), canvasWidth, 1,
                 sf::Color(12, 29, 46));
    }
    drawRect(0, 166, canvasWidth, 14, sf::Color(5, 13, 24));
}

void GraphicalApp::drawHeader() {
    const float pulse = 0.5f + 0.5f * std::sin(animationClock_.getElapsedTime().asSeconds() * 3.2f);
    drawRect(0, 0, canvasWidth, 28, sf::Color(12, 24, 38));
    drawPixelText("EMERGENCY", 10, 7, red, 2);
    drawPixelText("TYCOON", 132, 7, white, 2);
    drawRect(10, 25, 299, 1 + pulse, sf::Color(219, 45,
             static_cast<std::uint8_t>(55 + pulse * 65)));
    drawRect(282, 6, 22, 16, redDark);
    drawRect(291, 8, 4, 12, white);
    drawRect(287, 12, 12, 4, white);
}

void GraphicalApp::drawMainMenu() {
    const float animationTime = animationClock_.getElapsedTime().asSeconds();
    for (int layer = 3; layer >= 0; --layer) {
        const float radius = 28.f + static_cast<float>(layer) * 12.f;
        sf::CircleShape glow(radius, 48);
        glow.setOrigin({radius, radius});
        glow.setPosition({62.f, 96.f});
        glow.setFillColor(sf::Color(
            36, 143, 176,
            static_cast<std::uint8_t>(7 + (3 - layer) * 4)));
        window_.draw(glow);
    }
    const float motePulse = 0.5f + 0.5f * std::sin(animationTime * 1.6f);
    for (int mote = 0; mote < 7; ++mote) {
        const float x = 18.f + mote * 17.f +
                        std::sin(animationTime * 0.7f + mote) * 3.f;
        const float y = 42.f + std::fmod(animationTime * (2.f + mote * 0.1f) +
                                             mote * 19.f,
                                         112.f);
        const float radius = mote % 3 == 0 ? 2.2f : 1.2f;
        sf::CircleShape bokeh(radius, 12);
        bokeh.setPosition({x, y});
        bokeh.setFillColor(sf::Color(
            132, 206, 218,
            static_cast<std::uint8_t>(28 + motePulse * 22.f)));
        window_.draw(bokeh);
    }

    drawRect(137, 41, 170, 105, sf::Color(9, 24, 39, 205));
    drawRect(137, 41, 170, 1, sf::Color(111, 191, 211, 120));
    drawRect(137, 145, 170, 1, sf::Color(111, 191, 211, 70));
    drawRect(137, 41, 1, 105, sf::Color(111, 191, 211, 60));
    drawRect(306, 41, 1, 105, sf::Color(111, 191, 211, 60));

    drawHospitalBuilding(23, 52);
    drawDoctorSprite(45, 126);
    drawNurseSprite(83, 126);
    drawPixelText("DOCTOR", 32, 147, doctorBlue);
    drawPixelText("NURSE", 79, 147, nurseSkyBlue);

    drawButton(145, 58, 150, 18, "JUGAR", true, menuSelection_ == 0);
    drawButton(145, 89, 150, 13, "CONFIGURACION", true, menuSelection_ == 1);
    drawButton(145, 111, 150, 13, "ESTADISTICAS", true, menuSelection_ == 2);
    drawButton(145, 133, 150, 13, "SALIR", true, menuSelection_ == 3);
    drawPixelText("HOSPITAL EN ALERTA", 145, 152, pale);
    drawPixelText("GESTION HOSPITALARIA", 145, 164, disabled);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
}

void GraphicalApp::drawSaveSlots() {
    drawPixelText("ELIGE UNA PARTIDA", 91, 38, white, 2);
    drawPixelText("TRES RANURAS  -  LIBERA UNA PARA CREAR OTRA",
                  20, 52, pale);
    for (std::size_t slot = 0; slot < saveSlots_.size(); ++slot) {
        const float y = 68.f + static_cast<float>(slot) * 29.f;
        const SaveSlotInfo& info = saveSlots_[slot];
        drawRect(12, y - 2, 296, 25,
                 slot == selectedSaveSlot_ ? sf::Color(22, 53, 71)
                                            : sf::Color(15, 36, 54));
        drawRect(12, y - 2, 2, 25,
                 slot == selectedSaveSlot_ ? sf::Color(115, 223, 180)
                                            : sf::Color(55, 88, 108));
        drawPixelText("RANURA " + std::to_string(slot + 1), 19, y, white);
        std::string details;
        if (!info.exists) {
            details = "VACIA - PARTIDA NUEVA";
        } else if (!info.valid) {
            details = "ARCHIVO DANADO";
        } else {
            details = "DIA " + std::to_string(info.day) +
                      " TURNO " + std::to_string(info.shift) +
                      " $" + std::to_string(static_cast<int>(info.funds)) +
                      " REP " + std::to_string(info.reputation);
        }
        drawPixelText(details, 19, y + 9,
                      info.valid ? pale : info.exists
                                          ? sf::Color(255, 142, 164)
                                          : sf::Color(137, 172, 181));
        drawButton(164, y + 2, 63, 16,
                   info.valid ? "CARGAR" : info.exists ? "DANADA" : "JUGAR",
                   !info.exists || info.valid, slot == selectedSaveSlot_);
        const bool confirming = confirmDeleteSlot_ == slot;
        drawButton(233, y + 2, 70, 16,
                   confirming ? "CONFIRMAR" : "BORRAR",
                   info.exists, confirming);
    }
    drawButton(222, 157, 82, 13, "VOLVER", true, true);
    drawPixelText(notice_.empty() ? "BORRAR REQUIERE CONFIRMACION" : notice_,
                  18, 165, pale);
}

void GraphicalApp::drawSettings() {
    drawPixelText("CONFIGURACION", 82, 40, white, 2);
    drawPixelText("RESOLUCION PIXEL-PERFECT", 80, 58, pale);
    drawButton(88, 75, 24, 12, "<", true, settingsSelection_ == 0);
    drawButton(116, 75, 94, 12,
               std::string(windowLabels[settings_.resolutionIndex]), true,
               settingsSelection_ == 0);
    drawButton(214, 75, 24, 12, ">", true, settingsSelection_ == 0);
    drawButton(94, 102, 152, 12,
               settings_.fullscreen ? "PANTALLA: COMPLETA" : "PANTALLA: VENTANA",
               true, settingsSelection_ == 1);
    drawButton(105, 132, 110, 12, "VOLVER", true, settingsSelection_ == 2);
    drawPixelText("ESCALA ENTERA PARA CONSERVAR PIXELES", 43, 160, pale);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
}

void GraphicalApp::drawStatistics() {
    std::size_t treated = 0;
    std::size_t rejected = 0;
    std::size_t lost = 0;
    for (const int key : patientRecordOrder_) {
        std::istringstream record(patientHistory_.at(key));
        std::string name;
        std::string outcome;
        int day = 0;
        int shift = 0;
        std::string triage;
        std::string injuries;
        int patientId = 0;
        if (!(record >> std::quoted(name) >> std::quoted(outcome) >> day >>
              shift >> std::quoted(triage) >> std::quoted(injuries) >>
              patientId)) {
            continue;
        }
        if (outcome == "ATENDIDO") ++treated;
        else if (outcome == "RECHAZADO") ++rejected;
        else if (outcome == "MORGUE") ++lost;
    }

    drawPixelText("REGISTRO DEL HOSPITAL", 62, 38, white, 2);
    drawPixelText("CASOS " + std::to_string(patientRecordOrder_.size()) +
                      "  ATENDIDOS " + std::to_string(treated),
                  24, 55, sf::Color(141, 213, 255));
    drawPixelText("RECHAZADOS " + std::to_string(rejected) +
                      "  MORGUE " + std::to_string(lost),
                  24, 66, sf::Color(255, 177, 193));
    drawPixelText("PACIENTE / RESULTADO / TRIAJE Y LESIONES",
                  15, 79, pale);

    constexpr int recordsPerPage = 3;
    const int lastIndex = static_cast<int>(patientRecordOrder_.size()) - 1 -
                          statisticsPage_ * recordsPerPage;
    for (int row = 0; row < recordsPerPage; ++row) {
        const int index = lastIndex - row;
        if (index < 0) break;
        const int key = patientRecordOrder_[static_cast<std::size_t>(index)];
        std::istringstream record(patientHistory_.at(key));
        std::string name;
        std::string outcome;
        int day = 0;
        int shift = 0;
        std::string triage;
        std::string injuries;
        int patientId = 0;
        if (!(record >> std::quoted(name) >> std::quoted(outcome) >> day >>
              shift >> std::quoted(triage) >> std::quoted(injuries) >>
              patientId)) {
            continue;
        }
        if (name.size() > 8) name.resize(8);
        const float y = 92.f + row * 20.f;
        drawPixelText("#" + std::to_string(patientId) + " " + name + " " +
                          outcome + " D" + std::to_string(day) + "T" +
                          std::to_string(shift),
                      17, y, outcome == "MORGUE" ? sf::Color(255, 142, 164)
                                                 : white);
        drawPixelText("TRIAJE " + triage + "  " + injuries, 25, y + 9, pale);
    }
    const int pageCount = static_cast<int>(
        (patientRecordOrder_.size() + recordsPerPage - 1) / recordsPerPage);
    drawButton(8, 150, 78, 12, "ANTERIOR", statisticsPage_ > 0,
               statisticsPage_ > 0);
    drawButton(92, 150, 78, 12, "SIGUIENTE",
               statisticsPage_ + 1 < pageCount,
               statisticsPage_ + 1 < pageCount);
    drawButton(234, 150, 78, 12, "VOLVER", true, true);
    if (patientRecordOrder_.empty()) {
        drawPixelText("AUN NO HAY CASOS REGISTRADOS", 56, 112, pale);
    }
    drawPixelText("ESC: VOLVER", 117, 173, pale);
}

void GraphicalApp::drawTeamManagement() {
    const auto& staff = simulation_->getStaff();
    constexpr std::size_t membersPerPage = 5;
    const int pageCount = static_cast<int>(
        (staff.size() + membersPerPage - 1) / membersPerPage);
    teamPage_ = std::clamp(teamPage_, 0, std::max(0, pageCount - 1));

    drawRect(12, 50, 296, 112, sf::Color(4, 10, 18));
    drawRect(10, 48, 296, 112, sf::Color(18, 39, 59));
    drawRect(10, 48, 296, 1, sf::Color(118, 210, 223));
    drawPixelText("EQUIPO PARA EL PROXIMO DIA", 55, 52, white);
    drawPixelText("NOMBRE / RANGO / EXPERIENCIA / FATIGA", 17, 62, pale);

    const std::size_t first = static_cast<std::size_t>(teamPage_) *
                              membersPerPage;
    for (std::size_t row = 0; row < membersPerPage; ++row) {
        const std::size_t index = first + row;
        if (index >= staff.size()) break;
        const core::StaffMember& member = staff[index];
        const float y = 69.f + static_cast<float>(row) * 16.f;
        drawRect(15, y - 2, 294, 16,
                 row % 2 == 0 ? sf::Color(23, 49, 70)
                              : sf::Color(20, 44, 63));

        const char* grade = member.getGrade() == core::StaffGrade::Junior
                                ? "JR"
                            : member.getGrade() == core::StaffGrade::Experienced
                                ? "SR"
                                : "EXP";
        drawMiniStaffSprite(18.f, y - 1.f, member.getRole());
        drawPixelText("#" + std::to_string(member.getId()) + " " +
                          staffDisplayName(member) + " " + grade + " " +
                          std::to_string(member.getLevel()) + "/" +
                          std::to_string(member.getMaximumLevel()),
                      34, y, white);
        const int xpTarget = member.getExperienceToNextLevel();
        drawPixelText("XP " + std::to_string(member.getExperience()) + "/" +
                          std::to_string(xpTarget) + " FATIGA " +
                          std::to_string(member.getFatigue()) + "% " +
                          (member.isOnDuty() ? "TURNO" : "DESC."),
                      34, y + 8,
                      member.getFatigue() >= 70 ? sf::Color(255, 174, 119)
                                                : pale);
        const int upgradeCost = simulation_->upgradeCost(member.getId());
        const sf::Color dutyColor = member.isOnDuty()
                                        ? sf::Color(111, 237, 133)
                                        : sf::Color(225, 76, 78);
        drawRect(209, y, 59, 13, sf::Color(4, 10, 18));
        drawRect(207, y - 1, 59, 13, dutyColor);
        drawRect(207, y - 1, 59, 1, sf::Color(241, 244, 238));
        drawRect(207, y + 11, 59, 1, sf::Color(32, 43, 50));
        drawPixelText(member.isOnDuty() ? "TURNO" : "DESCANSAR",
                      210, y + 2, sf::Color(12, 28, 32));
        drawButton(270, y - 1, 39, 13,
                   upgradeCost > 0 ? "$" + std::to_string(upgradeCost)
                                   : "MAX",
                   upgradeCost > 0 && simulation_->getFunds() >= upgradeCost,
                   false);
    }

    drawButton(10, 149, 68, 12, "ANTERIOR", teamPage_ > 0, teamPage_ > 0);
    drawPixelText(std::to_string(teamPage_ + 1) + "/" +
                      std::to_string(std::max(1, pageCount)),
                  90, 151, pale);
    drawButton(115, 149, 68, 12, "SIGUIENTE",
               teamPage_ + 1 < pageCount, teamPage_ + 1 < pageCount);
    drawButton(236, 149, 73, 12, "FACTURA", true, true);
    drawPixelText("OFF: DESCANSA PROXIMO TURNO  ESC: FACTURA",
                  40, 173, pale);
}

void GraphicalApp::drawGame() {
    if (!simulation_) return;
    const int day = preview_ ? preview_->day
                   : liveMode_ && liveReport_ ? liveReport_->day
                                               : simulation_->getDay();
    const int shift = preview_ ? preview_->shift
                     : liveMode_ && liveReport_ ? liveReport_->shift
                                                 : simulation_->getShift();
    drawPixelText("DIA " + std::to_string(day) + " TURNO " +
                      std::to_string(shift) + "/2",
                  8, 33, white);
    drawPixelText("$" + std::to_string(static_cast<int>(simulation_->getFunds())),
                  liveRunning_ ? 132.f : 176.f, 33,
                  sf::Color(255, 224, 135));
    drawPixelText("REP " + std::to_string(simulation_->getReputation()),
                  liveRunning_ ? 180.f : 236.f, 33,
                  sf::Color(115, 235, 179));
    int doctorLevel = 1;
    for (const core::StaffMember& member : simulation_->getStaff()) {
        if (member.getRole() == core::StaffRole::Doctor) {
            doctorLevel = std::max(doctorLevel, member.getEffectiveLevel());
        }
    }
    if (!liveMode_) drawDoctorSprite(287, 29, doctorLevel);
    if (liveRunning_) {
        drawPixelText("SIMULACION EN VIVO", 8, 43,
                      sf::Color(125, 209, 228));
    } else if (liveMode_) {
        drawPixelText("PREPARA EL HOSPITAL", 8, 43,
                      sf::Color(125, 209, 228));
    } else if (lastReport_) {
        drawPixelText("ATENDIDOS " +
                          std::to_string(lastReport_->treatedPatientIds.size()) +
                          "  ESPERA " +
                          std::to_string(lastReport_->waitingPatientIds.size()) +
                          "  MORGUE " +
                          std::to_string(lastReport_->lostPatientIds.size()),
                      8, 43, sf::Color(125, 225, 160));
    } else if (preview_) {
        drawPixelText("NUEVOS PACIENTES " + std::to_string(preview_->newArrivals),
                      8, 43, sf::Color(255, 200, 115));
    }

    if (gameFinished_ && !showingDaySummary_) {
        drawRect(21, 55, 278, 72, panel);
        drawPixelText("HOSPITAL CERRADO", 75, 67, red, 2);
        drawPixelText("LA REPUTACION LLEGO A CERO", 63, 91, white);
        drawButton(90, 133, 140, 15, "VOLVER AL MENU", true, true);
        return;
    }
    if (liveRunning_) {
        drawLiveHospitalScene(animationClock_.getElapsedTime().asSeconds());
        const simulation::Event& event = preview_ ? preview_->event
                                                   : liveReport_->event;
        drawPixelText(eventLabel(event.type) + "  +" +
                          std::to_string(event.additionalPatients),
                      8, 52,
                      event.type == simulation::EventType::Routine
                          ? sf::Color(125, 209, 228)
                          : sf::Color(255, 142, 92));
        const std::string speedLabel = liveSpeedIndex_ == 0 ? "0.5X"
                                         : liveSpeedIndex_ == 1 ? "1X"
                                                                : "2X";
        drawButton(223, 32, 43, 14, speedLabel, true, true);
        drawButton(273, 32, 39, 14,
                   showingTeamPanel_ ? "VOLVER"
                   : showingDaySummary_ || livePaused_ ? "SEGUIR"
                   : "PAUSA",
                   true, livePaused_);
        if (showingEventCard_) {
            drawEventCard(animationClock_.getElapsedTime().asSeconds());
            return;
        }
        if (showingDaySummary_) {
            if (showingTeamPanel_) {
                drawTeamManagement();
                return;
            }
            const sf::Color ink(44, 49, 52);
            drawRect(13, 54, 300, 52, sf::Color(4, 10, 18));
            drawRect(10, 51, 300, 52, sf::Color(236, 229, 204));
            drawRect(10, 51, 300, 1, sf::Color(255, 249, 224));
            drawRect(10, 102, 300, 1, sf::Color(179, 169, 145));
            drawPixelText("FACTURA DEL HOSPITAL  DIA " +
                              std::to_string(summaryDay_),
                          16, 54, ink);
            for (int dash = 0; dash < 28; ++dash) {
                drawRect(16 + dash * 10, 63, 5, 1,
                         sf::Color(190, 181, 157));
            }
            const auto drawFallingLine =
                [this](const std::string& text, int row, float y,
                       sf::Color color) {
                    const float elapsed =
                        daySummaryElapsed_ - 0.2f - row * 0.48f;
                    if (elapsed < 0.f) return;
                    const float progress = std::clamp(elapsed / 0.42f, 0.f, 1.f);
                    const float eased = progress * progress * (3.f - 2.f * progress);
                    drawPixelText(text, 16, y - (1.f - eased) * 8.f, color);
                };
            drawFallingLine("LLEGARON " + std::to_string(dailyArrivals_) +
                                "  ATENDIDOS " + std::to_string(dailyTreated_),
                            0, 66.f, sf::Color(34, 95, 71));
            drawFallingLine("RECHAZADOS " +
                                std::to_string(dailyRejected_) + "  ESPERA " +
                                std::to_string(dailyWaiting_),
                            1, 76.f, sf::Color(123, 78, 38));
            drawFallingLine("MORGUE " + std::to_string(dailyLost_) +
                                "  INGRESOS $" +
                                std::to_string(static_cast<int>(dailyIncome_)) +
                                "  GASTOS $" +
                                std::to_string(static_cast<int>(dailyExpenses_)),
                            2, 86.f, ink);
            if (gameFinished_) {
                drawButton(102, 136, 116, 12, "VER CIERRE", true, true);
                drawPixelText("ENTER/SEGUIR: VER CIERRE", 78, 165, pale);
                return;
            }

            const core::Resources& resources = simulation_->getResources();
            const auto& staff = simulation_->getStaff();
            selectedStaffIndex_ %= staff.size();
            const core::StaffMember& selectedStaff =
                staff[selectedStaffIndex_];
            const int staffCost = simulation_->upgradeCost(selectedStaff.getId());
            const int doctorCost = simulation_->hireCost(
                core::StaffRole::Doctor, doctorGrades[selectedDoctorGrade_]);
            const int machineLevel =
                resources.getmachine(machineTypes[selectedMachine_]);
            const int machineCost =
                simulation_->machineUpgradeCost(machineTypes[selectedMachine_]);
            const core::SupplyType supply = supplyTypes[selectedSupply_];
            const int supplyCost = simulation::Simulation::supplyPrice(supply);

            drawButton(8, 108, 11, 11, "<", true, false);
            drawButton(21, 108, 145, 11,
                       "PERS #" + std::to_string(selectedStaff.getId()) +
                           " N" + std::to_string(selectedStaff.getLevel()) +
                           " F" + std::to_string(selectedStaff.getFatigue()) +
                           "%",
                       true, false);
            drawButton(167, 108, 11, 11, ">", true, false);
            drawButton(180, 108, 68, 11,
                       staffCost > 0 ? "$" + std::to_string(staffCost) + " UP"
                                     : "MAX",
                       staffCost > 0 && simulation_->getFunds() >= staffCost,
                       false);
            drawButton(252, 108, 60, 11,
                       selectedStaff.isOnDuty() ? "DESCANSO" : "ACTIVAR",
                       true, !selectedStaff.isOnDuty());
            drawButton(8, 121, 11, 11, "<", true, false);
            drawButton(21, 121, 180, 11,
                       std::string(doctorGradeLabels[selectedDoctorGrade_]) +
                            " $" + std::to_string(doctorCost),
                       simulation_->getFunds() >= doctorCost, false);
            drawButton(204, 121, 11, 11, ">", true, false);
            drawButton(8, 134, 11, 11, "<", true, false);
            drawButton(21, 134, 163, 11,
                       std::string(machineLabels[selectedMachine_]) + " NIV " +
                            std::to_string(machineLevel),
                       true, false);
            drawButton(187, 134, 11, 11, ">", true, false);
            drawButton(204, 134, 108, 11,
                       machineCost > 0 ? "MEJORAR $" +
                                              std::to_string(machineCost)
                                       : "MAXIMO",
                       machineCost > 0 &&
                           simulation_->getFunds() >= machineCost,
                       false);
            drawButton(8, 147, 11, 11, "<", true, false);
            drawButton(21, 147, 187, 11,
                       std::string(supplyLabels[selectedSupply_]) + " " +
                            std::to_string(resources.getsupply(supply)),
                       true, false);
            drawButton(211, 147, 11, 11, ">", true, false);
            drawButton(228, 147, 84, 11,
                       "COMPRAR $" + std::to_string(supplyCost),
                       simulation_->getFunds() >= supplyCost &&
                           resources.canStoreSupply(1),
                       false);
            drawPixelText("ENTER: SIGUIENTE DIA", 16, 165, pale);
            drawPixelText("STOCK " +
                              std::to_string(resources.getStorageUsed()) +
                              "/" + std::to_string(resources.getStorageCapacity()),
                          145, 165, pale);
            drawButton(239, 163, 73, 13, "EQUIPO", true, true);
            if (!notice_.empty()) drawPixelText(notice_, 8, 173, pale);
            return;
        }
        if (liveReport_) {
            drawPixelText("ATENDIDOS " +
                              std::to_string(liveReport_->treatedPatientIds.size()) +
                              "   ESPERA " +
                              std::to_string(liveReport_->waitingPatientIds.size()) +
                              "   MORGUE " +
                              std::to_string(liveReport_->lostPatientIds.size()),
                          8, 165, sf::Color(185, 201, 209));
        } else {
            drawPixelText("LLEGADAS " +
                              std::to_string(preview_ ? preview_->newArrivals : 0) +
                              "   ESPACIO PARA CADA PACIENTE",
                          8, 165, sf::Color(185, 201, 209));
        }
        if (livePaused_) {
            drawPixelText("PAUSADO ENTER/ESPACIO PARA SEGUIR",
                          65, 173, white);
        } else if (liveReport_ && !liveReport_->doctorThoughts.empty()) {
            const simulation::DoctorThought& thought =
                liveReport_->doctorThoughts.back();
            drawPixelText("DR#" + std::to_string(thought.patientId) + ": " +
                              thought.explanation,
                          8, 173, sf::Color(183, 225, 255));
        } else {
            drawPixelText("IZQ/DER: VEL. ENTER: PAUSA ESC: MENU",
                          48, 173, pale);
        }
        return;
    }
    if (liveMode_) {
        drawLiveHospitalScene(animationClock_.getElapsedTime().asSeconds());
    } else {
        drawHospitalScene(animationClock_.getElapsedTime().asSeconds());
    }
    if (preview_) {
        drawPixelText(eventLabel(preview_->event.type), 8, 51,
                      preview_->event.type == simulation::EventType::Routine
                          ? sf::Color(125, 209, 228)
                          : sf::Color(255, 142, 92));
    } else {
        drawPixelText("PREPARA EQUIPO Y SUMINISTROS", 8, 51,
                      sf::Color(125, 209, 228));
    }

    const core::Resources& resources = simulation_->getResources();
    const int doctorCost = simulation_->hireCost(
        core::StaffRole::Doctor, doctorGrades[selectedDoctorGrade_]);
    const int machineCost =
        simulation_->machineUpgradeCost(machineTypes[selectedMachine_]);

    drawPixelText("EQUIPO", 8, 108, sf::Color(103, 225, 242));
    drawPixelText("ALMACEN " + std::to_string(resources.getStorageUsed()) +
                      "/" + std::to_string(resources.getStorageCapacity()),
                  205, 108, pale);
    drawButton(8, 118, 11, 11, "<", true, false);
    drawButton(21, 118, 180, 11,
                std::string(doctorGradeLabels[selectedDoctorGrade_]) + " $" +
                    std::to_string(doctorCost),
                simulation_->getFunds() >= doctorCost, false);
    drawButton(204, 118, 11, 11, ">", true, false);
    drawButton(224, 118, 88, 11,
               liveMode_ ? "INICIAR" : "RESOLVER", true, true);

    const int machineLevel = resources.getmachine(machineTypes[selectedMachine_]);
    const std::string machineAction = machineLevel == 0 ? "INSTALAR $"
                                                         : "MEJORAR $";
    drawButton(8, 137, 11, 11, "<", true, false);
    drawButton(21, 137, 163, 11,
               std::string(machineLabels[selectedMachine_]) + " NIV " +
                   std::to_string(machineLevel), true, false);
    drawButton(187, 137, 11, 11, ">", true, false);
    drawButton(204, 137, 108, 11,
               machineCost > 0 ? machineAction + std::to_string(machineCost)
                               : "NIVEL MAXIMO",
                machineCost > 0 &&
                    simulation_->getFunds() >= machineCost,
                false);

    const core::SupplyType supply = supplyTypes[selectedSupply_];
    const int availableSupply = resources.getsupply(supply);
    const int supplyCost = simulation::Simulation::supplyPrice(supply);
    drawButton(8, 156, 11, 11, "<", true, false);
    drawButton(21, 156, 187, 11,
               std::string(supplyLabels[selectedSupply_]) + " " +
                    std::to_string(availableSupply), true, false);
    drawButton(211, 156, 11, 11, ">", true, false);
    drawButton(228, 156, 84, 11,
               "COMPRAR $" + std::to_string(supplyCost),
                simulation_->getFunds() >= supplyCost &&
                    resources.canStoreSupply(1),
               false);
    const std::string status = notice_.empty()
                                   ? (liveMode_
                                          ? "ENTER: INICIAR PRUEBA   ESC: MENU"
                                          : "ENTER: AVANZAR   ESC: MENU")
                                   : notice_;
    drawPixelText(status, 8, 173, pale);
}

void GraphicalApp::drawLiveHospitalScene(float animationTime) {
    const sf::Color wall(17, 27, 40);
    const sf::Color floorA(30, 43, 57);
    const sf::Color floorB(27, 39, 53);
    const sf::Color intake(117, 76, 48);
    const sf::Color room(34, 91, 139);
    const sf::Color discharge(35, 105, 73);
    const sf::Color morgue(70, 47, 61);

    // Departments and their corridor follow the user's floor-plan sketch.
    drawRect(7, 61, 72, 101, wall);
    drawRect(10, 64, 66, 95, intake);
    drawRect(82, 61, 153, 101, wall);
    drawRect(85, 64, 147, 95, room);
    drawRect(238, 61, 74, 49, wall);
    drawRect(241, 64, 68, 43, discharge);
    drawRect(238, 113, 74, 49, wall);
    drawRect(241, 116, 68, 43, morgue);
    drawRect(238, 84, 7, 13, discharge);
    drawRect(238, 122, 7, 13, morgue);

    for (int row = 0; row < 5; ++row) {
        for (int column = 0; column < 4; ++column) {
            const sf::Color tile = (row + column) % 2 == 0 ? floorA : floorB;
            drawRect(12 + column * 16, 83 + row * 15, 14, 13, tile);
        }
    }
    drawPixelText("ADMISION", 17, 67, sf::Color(255, 211, 160));
    drawPixelText("ENTRADA", 18, 148, sf::Color(255, 211, 160));
    drawRect(72, 99, 13, 23, sf::Color(181, 126, 76));
    drawRect(77, 101, 4, 18, sf::Color(219, 177, 122));

    // Warm waiting seats in admissions.
    for (int seat = 0; seat < 3; ++seat) {
        const float y = 87.f + seat * 19.f;
        drawRect(18, y + 7, 37, 3, sf::Color(89, 54, 38));
        drawRect(20, y, 33, 7, sf::Color(174, 120, 72));
        drawRect(21, y + 10, 2, 6, sf::Color(70, 51, 41));
        drawRect(50, y + 10, 2, 6, sf::Color(70, 51, 41));
    }

    drawPixelText("HABITACIONES", 123, 67, sf::Color(166, 221, 255));
    // Three open examination rooms, with beds and monitors.
    for (int bay = 0; bay < 3; ++bay) {
        const float x = 89.f + bay * 47.f;
        drawRect(x, 77, 43, 75, sf::Color(39, 102, 150));
        drawRect(x, 77, 1, 75, sf::Color(86, 158, 200));
        drawRect(x + 42, 77, 1, 75, sf::Color(86, 158, 200));
        drawRect(x + 4, 92, 29, 12, sf::Color(173, 201, 213));
        drawRect(x + 6, 88, 9, 6, sf::Color(224, 235, 234));
        drawRect(x + 4, 104, 2, 12, sf::Color(26, 51, 70));
        drawRect(x + 31, 104, 2, 12, sf::Color(26, 51, 70));
        drawRect(x + 34, 81, 6, 9, sf::Color(18, 41, 58));
        drawRect(x + 35, 82, 4, 2,
                 std::sin(animationTime * 5.f + bay) > 0.f
                     ? sf::Color(110, 238, 192)
                     : sf::Color(48, 115, 126));
        drawRect(x + 35, 86, 4, 1, sf::Color(111, 167, 194));
    }

    // Corridor connects intake to treatment, then splits to discharge/morgue.
    drawRect(77, 108, 169, 13, sf::Color(56, 66, 76));
    for (int dash = 0; dash < 9; ++dash) {
        drawRect(82 + dash * 18, 114, 9, 1, sf::Color(106, 116, 122));
    }
    drawRect(229, 104, 14, 10, discharge);
    drawRect(229, 120, 14, 10, morgue);
    drawPixelText("ALTA", 258, 67, sf::Color(164, 246, 187));
    drawPixelText("MORGUE", 250, 119, sf::Color(255, 179, 196));
    drawRect(250, 82, 49, 12, sf::Color(31, 79, 59));
    drawRect(254, 79, 7, 6, sf::Color(109, 145, 98));
    drawRect(266, 84, 27, 3, sf::Color(105, 188, 130));
    drawRect(249, 135, 50, 14, sf::Color(49, 35, 47));
    drawRect(252, 132, 9, 7, sf::Color(101, 75, 80));

    const float phaseTime =
        liveReport_ ? liveElapsed_ - patientIntakeDuration : liveElapsed_;
    const auto maximumSeverity = [](const simulation::PatientCase& patient) {
        int severity = 0;
        for (const core::Injury& injury : patient.patient.getInjuries()) {
            severity = std::max(severity, injury.getseverity());
        }
        return severity;
    };
    const auto isCriticalArrival = [&](std::size_t index) {
        return index >= liveArrivalStartIndex_ &&
               index < livePatients_.size() &&
               maximumSeverity(livePatients_[index]) >= 3;
    };
    const auto arrivalStagger = [&](std::size_t index) {
        if (index < liveArrivalStartIndex_) return 0.f;
        if (isCriticalArrival(index)) {
            int ambulanceRank = 0;
            for (std::size_t prior = liveArrivalStartIndex_; prior < index;
                 ++prior) {
                if (isCriticalArrival(prior)) ++ambulanceRank;
            }
            return static_cast<float>(ambulanceRank) * 1.1f;
        }
        return static_cast<float>(index - liveArrivalStartIndex_) * 0.38f;
    };
    std::vector<int> escortingNurses;
    if (liveReport_) {
        for (const simulation::TreatmentAssignment& assignment :
             liveReport_->treatmentAssignments) {
            const auto patientIt = std::find_if(
                livePatients_.begin(), livePatients_.end(),
                [&assignment](const simulation::PatientCase& patient) {
                    return patient.patient.getid() == assignment.patientId;
                });
            if (patientIt == livePatients_.end()) continue;
            const std::size_t patientIndex = static_cast<std::size_t>(
                std::distance(livePatients_.begin(), patientIt));
            const float treatmentTime =
                phaseTime - arrivalStagger(patientIndex);
            if (treatmentTime >= 4.8f && treatmentTime < 6.8f) {
                escortingNurses.push_back(assignment.nurseId);
            }
        }
    }

    int doctorIndex = 0;
    int nurseIndex = 0;
    for (const core::StaffMember& member : simulation_->getStaff()) {
        if (!member.isOnDuty()) continue;
        if (member.getRole() == core::StaffRole::Nurse &&
            std::find(escortingNurses.begin(), escortingNurses.end(),
                      member.getId()) != escortingNurses.end()) {
            continue;
        }
        const float bob = std::sin(animationTime * 3.2f +
                                   member.getId() * 0.9f) * 1.2f;
        if (member.getRole() == core::StaffRole::Doctor) {
            const float x = 102.f + (doctorIndex % 3) * 47.f;
            const float y = 119.f + (doctorIndex / 3) * 18.f + bob;
            drawDoctorSprite(x, y, member.getEffectiveLevel());
            drawRect(x + 1, y + 18, 15, 2, sf::Color(20, 38, 54));
            drawRect(x + 1, y + 18, 15.f * member.getFatigue() / 100.f, 2,
                     member.getFatigue() >= 70 ? sf::Color(236, 108, 94)
                                               : sf::Color(255, 193, 88));
            ++doctorIndex;
        } else {
            const float x = 117.f + (nurseIndex % 3) * 47.f;
            const float y = 130.f - (nurseIndex / 3) * 14.f + bob;
            drawNurseSprite(x, y);
            drawRect(x + 1, y + 18, 15, 2, sf::Color(20, 38, 54));
            drawRect(x + 1, y + 18, 15.f * member.getFatigue() / 100.f, 2,
                     member.getFatigue() >= 70 ? sf::Color(236, 108, 94)
                                               : sf::Color(255, 193, 88));
            ++nurseIndex;
        }
    }

    // Patients discharged in earlier shifts wait in the green lounge until
    // the day summary, while previous deaths remain visible in the morgue.
    for (std::size_t index = 0;
         index < std::min<std::size_t>(6, dailyTreatedCases_.size()); ++index) {
        const int id = dailyTreatedCases_[index].patient.getid();
        const bool inCurrentShift = std::any_of(
            livePatients_.begin(), livePatients_.end(),
            [id](const simulation::PatientCase& patient) {
                return patient.patient.getid() == id;
            });
        if (!showingDaySummary_ && inCurrentShift) continue;
        const float x = 246.f + static_cast<float>(index % 3) * 19.f;
        const float y = 77.f + static_cast<float>(index / 3) * 17.f;
        drawPatientSprite(x, y, sf::Color(133, 224, 164),
                          animationTime + static_cast<float>(index), false);
    }
    for (std::size_t index = 0;
         index < std::min<std::size_t>(4, dailyLostCases_.size()); ++index) {
        const int id = dailyLostCases_[index].patient.getid();
        const bool inCurrentShift = std::any_of(
            livePatients_.begin(), livePatients_.end(),
            [id](const simulation::PatientCase& patient) {
                return patient.patient.getid() == id;
            });
        if (!showingDaySummary_ && inCurrentShift) continue;
        const float x = 246.f + static_cast<float>(index % 2) * 29.f;
        const float y = 137.f + static_cast<float>(index / 2) * 12.f;
        drawStretcherSprite(x, y);
    }

    const auto injuryTag = [](const simulation::PatientCase& patient) {
        const auto& injuries = patient.patient.getInjuries();
        if (injuries.empty()) return std::string("CASO");
        if (injuries.size() > 1) {
            std::string primary =
                core::toString(injuries.front().gettypeinjury());
            if (primary.size() > 4) primary.resize(4);
            return primary + "+" + std::to_string(injuries.size() - 1);
        }
        std::string label = core::toString(injuries.front().gettypeinjury());
        if (label.size() > 5) label.resize(5);
        label += std::to_string(injuries.front().getseverity());
        return label;
    };
    const auto drawPatientBubble =
        [this](float patientX, float patientY, const std::string& line1,
               const std::string& line2, sf::Color border, std::size_t index) {
            constexpr float bubbleWidth = 44.f;
            constexpr float bubbleHeight = 16.f;
            const float bubbleX = std::clamp(patientX + 7.f - bubbleWidth / 2.f,
                                             8.f, canvasWidth - bubbleWidth - 8.f);
            const float verticalStagger =
                (index % 2 == 0) ? 0.f : 3.f;
            const float bubbleY = std::clamp(
                patientY - 19.f - verticalStagger, 59.f, 142.f);
            drawRect(bubbleX + 1, bubbleY + 1, bubbleWidth, bubbleHeight,
                     sf::Color(5, 12, 19, 210));
            drawRect(bubbleX, bubbleY, bubbleWidth, bubbleHeight,
                     sf::Color(236, 229, 204));
            drawRect(bubbleX, bubbleY, bubbleWidth, 1, border);
            drawRect(bubbleX, bubbleY + bubbleHeight - 1, bubbleWidth, 1,
                     border);
            drawPixelText(line1.substr(0, 6), bubbleX + 3, bubbleY + 1,
                          sf::Color(44, 49, 52));
            drawPixelText(line2.substr(0, 6), bubbleX + 3, bubbleY + 8,
                          sf::Color(44, 49, 52));
        };
    for (std::size_t index = 0;
         index < std::min<std::size_t>(8, livePatients_.size()); ++index) {
        const simulation::PatientCase& patient = livePatients_[index];
        const int id = patient.patient.getid();
        const bool treated = liveReport_ &&
            std::find(liveReport_->treatedPatientIds.begin(),
                      liveReport_->treatedPatientIds.end(), id) !=
                liveReport_->treatedPatientIds.end();
        const bool lost = liveReport_ &&
            std::find(liveReport_->lostPatientIds.begin(),
                      liveReport_->lostPatientIds.end(), id) !=
                liveReport_->lostPatientIds.end();
        const bool rejected = liveReport_ &&
            std::find(liveReport_->rejectedPatientIds.begin(),
                      liveReport_->rejectedPatientIds.end(), id) !=
                liveReport_->rejectedPatientIds.end();
        const simulation::TreatmentAssignment* assignment = nullptr;
        if (liveReport_) {
            const auto found = std::find_if(
                liveReport_->treatmentAssignments.begin(),
                liveReport_->treatmentAssignments.end(),
                [id](const simulation::TreatmentAssignment& candidate) {
                    return candidate.patientId == id;
                });
            if (found != liveReport_->treatmentAssignments.end()) {
                assignment = &*found;
            }
        }
        if (showingDaySummary_ && (treated || lost || rejected)) continue;
        const bool newArrival = index >= liveArrivalStartIndex_;
        const float roomX = 96.f + static_cast<float>(index % 3) * 47.f;
        const float roomY = 84.f + static_cast<float>(index / 3) * 20.f;
        float x = 18.f + static_cast<float>(index % 3) * 15.f;
        float y = 124.f + static_cast<float>(index / 3) * 13.f;
        bool walking = false;
        bool carried = false;
        bool onAmbulance = false;
        const bool ambulanceArrival = newArrival && !liveReport_ &&
                                      maximumSeverity(patient) >= 3;
        const float seatX =
            18.f + static_cast<float>(index % 3) * 15.f;
        const float seatY =
            124.f + static_cast<float>(index / 3) * 13.f;
        const float stagger = arrivalStagger(index);

        if (!liveReport_) {
            if (!newArrival) {
                x = seatX;
                y = seatY;
            } else {
                const float arrivalTime = liveElapsed_ - stagger;
                if (ambulanceArrival && arrivalTime >= 0.f &&
                    arrivalTime < 1.6f) {
                    const float approach =
                        std::clamp(arrivalTime / 1.15f, 0.f, 1.f);
                    const float departure =
                        std::clamp((arrivalTime - 1.15f) / 0.45f, 0.f, 1.f);
                    const float ambulanceX =
                        -29.f + 37.f * approach - 37.f * departure;
                    drawAmbulanceSprite(ambulanceX, 135.f, animationTime);
                    if (arrivalTime < 1.15f) {
                        x = ambulanceX + 13.f;
                        y = 132.f;
                        onAmbulance = true;
                    } else {
                        const float unload =
                            (arrivalTime - 1.15f) / 0.45f;
                        x = 21.f + (seatX - 21.f) * unload;
                        y = 132.f + (seatY - 132.f) * unload;
                        carried = true;
                    }
                } else if (ambulanceArrival && arrivalTime < 0.f) {
                    x = seatX;
                    y = seatY;
                } else {
                    const float walkStart = ambulanceArrival ? 1.6f : 0.f;
                    const float progress = std::clamp(
                        (arrivalTime - walkStart) / 2.8f, 0.f, 1.f);
                    const float eased =
                        progress * progress * (3.f - 2.f * progress);
                    const float entryX = ambulanceArrival ? 43.f : 12.f;
                    const float entryY = ambulanceArrival ? 128.f : 140.f;
                    x = entryX + (seatX - entryX) * eased;
                    y = entryY + (seatY - entryY) * eased;
                    walking = progress > 0.f && progress < 1.f;
                }
            }
        } else if (treated) {
            const float treatmentTime = phaseTime - stagger;
            const float walkInDuration = 2.f;
            const float treatmentStart = walkInDuration + 2.8f;
            if (treatmentTime < walkInDuration) {
                const float progress = std::clamp(
                    treatmentTime / walkInDuration, 0.f, 1.f);
                const float eased = progress * progress * (3.f - 2.f * progress);
                x = seatX + (roomX - seatX) * eased;
                y = seatY + (roomY - seatY) * eased;
                walking = progress > 0.f && progress < 1.f;
            } else if (treatmentTime < treatmentStart) {
                x = roomX;
                y = roomY + std::sin(animationTime * 3.f + index) * 0.5f;
            } else {
                const float progress =
                    std::clamp((treatmentTime - treatmentStart) / 2.f,
                               0.f, 1.f);
                if (progress < 0.58f) {
                    const float corridorProgress = progress / 0.58f;
                    const float eased = corridorProgress * corridorProgress *
                                        (3.f - 2.f * corridorProgress);
                    x = roomX + (224.f - roomX) * eased;
                    y = roomY + (112.f - roomY) * eased;
                } else {
                    const float exitProgress = (progress - 0.58f) / 0.42f;
                    const float eased = exitProgress * exitProgress *
                                        (3.f - 2.f * exitProgress);
                    x = 224.f + (252.f - 224.f) * eased;
                    y = 112.f + (82.f - 112.f) * eased;
                }
                walking = progress > 0.f && progress < 1.f;
            }
        } else if (lost) {
            const float transferTime = phaseTime - stagger;
            const float walkInDuration = 2.f;
            const float transferStart = walkInDuration + 2.8f;
            if (transferTime < walkInDuration) {
                const float progress = std::clamp(
                    transferTime / walkInDuration, 0.f, 1.f);
                const float eased = progress * progress * (3.f - 2.f * progress);
                x = seatX + (roomX - seatX) * eased;
                y = seatY + (roomY - seatY) * eased;
                walking = progress > 0.f && progress < 1.f;
            } else if (transferTime < transferStart) {
                x = roomX;
                y = roomY;
            } else {
                const float progress =
                    std::clamp((transferTime - transferStart) / 2.f,
                               0.f, 1.f);
                const float eased = progress * progress * (3.f - 2.f * progress);
                x = roomX + (259.f - roomX) * eased;
                y = roomY + (137.f - roomY) * eased;
                carried = true;
            }
        } else if (rejected) {
            const float progress =
                std::clamp((phaseTime - stagger) / 2.6f, 0.f, 1.f);
            const float eased = progress * progress * (3.f - 2.f * progress);
            x = seatX + (-18.f - seatX) * eased;
            y = seatY + (134.f - seatY) * eased;
            walking = progress > 0.f && progress < 1.f;
            if (progress >= 1.f) continue;
        } else {
            // Unserved cases stay in the warm intake zone for the next shift.
            x = seatX;
            y = seatY;
        }
        if (onAmbulance) {
            drawPatientSprite(x, y, triageColor(patient.getTriageColor()),
                              animationTime + static_cast<float>(index), false);
        } else if (carried) {
            drawStretcherSprite(x, y);
        } else {
            drawPatientSprite(x, y,
                              treated ? sf::Color(133, 224, 164)
                                      : triageColor(patient.getTriageColor()),
                              animationTime + static_cast<float>(index), walking);
        }
        const float patientTreatmentTime = phaseTime - stagger;
        if (treated && patientTreatmentTime >= 4.8f &&
            patientTreatmentTime < 6.8f && assignment != nullptr) {
            const auto escort = std::find_if(
                simulation_->getStaff().begin(), simulation_->getStaff().end(),
                [assignment](const core::StaffMember& member) {
                    return member.getId() == assignment->nurseId;
                });
            const float nurseBob =
                std::sin(animationTime * 12.f + static_cast<float>(index)) * 0.8f;
            if (escort != simulation_->getStaff().end()) {
                drawNurseSprite(x - 17.f, y - 1.f + nurseBob);
            }
        }
        std::string injuryLabel = injuryTag(patient);
        std::string stateLabel = "ESPERA";
        std::string firstLine = injuryLabel;
        sf::Color bubbleAccent(223, 177, 82);
        std::string reason = "SINEQ";
        if (liveReport_) {
            const auto thought = std::find_if(
                liveReport_->doctorThoughts.begin(),
                liveReport_->doctorThoughts.end(),
                [id](const simulation::DoctorThought& entry) {
                    return entry.patientId == id;
                });
            if (thought != liveReport_->doctorThoughts.end()) {
                if (thought->explanation.find("sangre") != std::string::npos)
                    reason = "SANGRE";
                else if (thought->explanation.find("medicos") !=
                         std::string::npos)
                    reason = "SINMED";
                else if (thought->explanation.find("enfermeria") !=
                         std::string::npos)
                    reason = "SINENF";
            }
        }
        if (rejected) {
            firstLine = reason;
            stateLabel = "RECHAZ";
            bubbleAccent = sf::Color(226, 72, 81);
        } else if (lost) {
            stateLabel = "MORGUE";
            bubbleAccent = sf::Color(130, 55, 78);
        } else if (treated) {
            const float timeSinceArrival = phaseTime - stagger;
            const int doctorId = assignment ? assignment->doctorId : 0;
            const std::string doctorTag =
                "D" + std::to_string(doctorId % 10);
            if (timeSinceArrival < 2.f) {
                stateLabel = doctorTag + "ASIG";
                bubbleAccent = sf::Color(87, 167, 224);
            } else if (timeSinceArrival < 4.8f) {
                stateLabel = doctorTag + "PROC";
                bubbleAccent = sf::Color(92, 176, 236);
            } else {
                stateLabel = doctorTag + "ALTA";
                bubbleAccent = sf::Color(111, 237, 133);
            }
        } else if (liveReport_ &&
                   patient.getTriageColor() == core::TriageColor::Red) {
            stateLabel = reason;
            bubbleAccent = sf::Color(242, 151, 89);
        }
        const bool showState = liveReport_ &&
                               (treated || lost || rejected ||
                                patient.getTriageColor() ==
                                    core::TriageColor::Red);
        if (!onAmbulance && showState) {
            drawPatientBubble(x, y, firstLine, stateLabel, bubbleAccent, index);
        }
        if (treated) {
            const float timeSinceDoctor =
                phaseTime - stagger - 2.f;
            const float popupTime = timeSinceDoctor - 3.45f;
            if (popupTime >= 0.f && popupTime < 1.3f) {
                const float rise = std::clamp(
                    popupTime / 1.3f, 0.f, 1.f);
                const float popupY = y - 8.f - rise * 7.f;
                drawPixelText("1", x + 5.f, popupY + 1.f,
                              sf::Color(7, 34, 25));
                drawPixelText("1", x + 4.f, popupY,
                              sf::Color(107, 255, 149));
            }
        }
    }

    drawPixelText("ESPERA " +
                      std::to_string(livePatients_.size() -
                          std::min(livePatients_.size(),
                                    liveReport_ ? liveReport_->treatedPatientIds.size() +
                                                      liveReport_->lostPatientIds.size() +
                                                      liveReport_->rejectedPatientIds.size()
                                               : std::size_t{0})),
                  16, 151, sf::Color(255, 222, 174));
    drawPixelText("VIVOS " + std::to_string(dailyTreatedCases_.size()),
                  250, 96, sf::Color(164, 246, 187));
}

void GraphicalApp::drawStretcherSprite(float x, float y) {
    drawRect(x, y + 15, 32, 2, sf::Color(4, 12, 19, 110));
    drawRect(x + 1, y + 5, 25, 3, sf::Color(208, 218, 216));
    drawRect(x + 2, y + 2, 12, 5, sf::Color(225, 184, 158));
    drawRect(x + 13, y + 4, 11, 4, sf::Color(104, 126, 141));
    drawRect(x + 4, y + 8, 2, 5, sf::Color(33, 42, 54));
    drawRect(x + 21, y + 8, 2, 5, sf::Color(33, 42, 54));
    drawRect(x + 3, y + 13, 4, 2, sf::Color(224, 185, 145));
    drawRect(x + 7, y + 13, 2, 2, sf::Color(35, 45, 55));
    drawRect(x + 24, y + 2, 7, 5, skin);
    drawRect(x + 23, y + 7, 8, 6, nurseSkyBlue);
    const float step = std::sin(animationClock_.getElapsedTime().asSeconds() * 12.f);
    drawRect(x + 24, y + 13 + (step > 0.f ? 1.f : 0.f), 3, 4,
             sf::Color(33, 63, 91));
    drawRect(x + 28, y + 13 + (step < 0.f ? 1.f : 0.f), 3, 4,
             sf::Color(33, 63, 91));
}

void GraphicalApp::drawAmbulanceSprite(float x, float y, float animationTime) {
    const bool redFlash = std::fmod(animationTime * 7.f, 1.f) < 0.5f;
    drawRect(x + 2, y + 16, 33, 2, sf::Color(4, 12, 19, 125));
    drawRect(x + 3, y + 11, 31, 3, sf::Color(22, 30, 39));
    drawRect(x + 1, y + 3, 23, 11, sf::Color(226, 235, 229));
    drawRect(x + 21, y + 6, 13, 8, sf::Color(205, 222, 224));
    drawRect(x + 24, y + 7, 7, 4, sf::Color(48, 91, 119));
    drawRect(x + 2, y + 9, 21, 3, red);
    drawRect(x + 9, y + 5, 2, 7, white);
    drawRect(x + 6, y + 7, 8, 2, white);
    drawRect(x + 26, y + 2, 5, 2,
             redFlash ? sf::Color(255, 72, 78) : sf::Color(80, 153, 245));
    drawRect(x + 4, y + 13, 7, 4, sf::Color(32, 40, 49));
    drawRect(x + 25, y + 13, 7, 4, sf::Color(32, 40, 49));
    drawRect(x + 5, y + 14, 3, 2, sf::Color(155, 183, 194));
    drawRect(x + 27, y + 14, 3, 2, sf::Color(155, 183, 194));
    drawRect(x, y + 7, 2, 3, sf::Color(255, 223, 133));
}

void GraphicalApp::drawEventCard(float animationTime) {
    if (!preview_) return;
    const simulation::Event& event = preview_->event;
    sf::Color accent(112, 211, 222);
    std::string subtitle = "RITMO NORMAL: EQUIPO EN ALERTA";
    switch (event.type) {
    case simulation::EventType::Routine:
        accent = sf::Color(112, 211, 222);
        subtitle = "RITMO NORMAL: EQUIPO EN ALERTA";
        break;
    case simulation::EventType::TrafficAccident:
        accent = sf::Color(246, 135, 73);
        subtitle = "ACCIDENTE: PREPARAR TRAUMA";
        break;
    case simulation::EventType::UniversityFight:
        accent = sf::Color(177, 137, 237);
        subtitle = "PELEA: ATENCION A CONTUSIONES";
        break;
    case simulation::EventType::DomesticDispute:
        accent = sf::Color(101, 173, 224);
        subtitle = "PROTOCOLO DE ATENCION SEGURA";
        break;
    case simulation::EventType::AttemptedMurder:
        accent = sf::Color(237, 78, 91);
        subtitle = "ALERTA ROJA: CASO CRITICO";
        break;
    case simulation::EventType::PoliceRaid:
        accent = sf::Color(91, 145, 231);
        subtitle = "OPERATIVO: RECIBIR HERIDOS";
        break;
    case simulation::EventType::FootballHooligans:
        accent = sf::Color(100, 195, 133);
        subtitle = "PARTIDO: MAS HERIDOS";
        break;
    case simulation::EventType::Epidemic:
        accent = sf::Color(151, 206, 107);
        subtitle = "BROTE: AISLAR CASOS DE FIEBRE";
        break;
    }

    drawRect(0, 28, canvasWidth, canvasHeight - 28,
             sf::Color(2, 8, 15, 185));
    const float bounce = std::max(0.f, 1.f - eventCardElapsed_ / 0.25f);
    const float panelY = 53.f - bounce * 12.f;
    drawRect(30, panelY + 3, 260, 92, sf::Color(3, 8, 15));
    drawRect(27, panelY, 266, 92, sf::Color(15, 31, 47));
    drawRect(27, panelY, 266, 2, accent);
    drawRect(27, panelY + 90, 266, 2, accent);

    const float pulse = 0.5f + 0.5f * std::sin(animationTime * 4.f);
    const sf::Color iconGlow(accent.r, accent.g, accent.b,
                             static_cast<std::uint8_t>(22 + pulse * 24.f));
    drawRect(39, panelY + 23, 46, 42, iconGlow);
    switch (event.type) {
    case simulation::EventType::Routine:
        drawRect(59, panelY + 29, 6, 28, white);
        drawRect(48, panelY + 40, 28, 6, white);
        drawRect(54, panelY + 35, 16, 16, accent);
        break;
    case simulation::EventType::TrafficAccident:
        drawRect(43, panelY + 53, 38, 2, white);
        drawRect(59, panelY + 47, 5, 6, sf::Color(245, 185, 91));
        drawRect(49, panelY + 33, 18, 7, sf::Color(185, 207, 213));
        drawRect(52, panelY + 41, 18, 7, accent);
        drawRect(54, panelY + 39, 3, 3, white);
        break;
    case simulation::EventType::UniversityFight:
        drawRect(47, panelY + 31, 10, 10, sf::Color(239, 195, 155));
        drawRect(68, panelY + 31, 10, 10, sf::Color(239, 195, 155));
        drawRect(45, panelY + 42, 14, 14, sf::Color(81, 137, 221));
        drawRect(66, panelY + 42, 14, 14, accent);
        drawRect(58, panelY + 39, 10, 2, white);
        break;
    case simulation::EventType::DomesticDispute:
        drawRect(58, panelY + 30, 8, 28, accent);
        drawRect(48, panelY + 36, 28, 8, accent);
        drawRect(49, panelY + 31, 26, 25, sf::Color(18, 39, 59));
        drawRect(59, panelY + 37, 7, 14, white);
        drawRect(55, panelY + 41, 15, 6, white);
        break;
    case simulation::EventType::AttemptedMurder:
        drawRect(59, panelY + 29, 7, 30, accent);
        drawRect(48, panelY + 40, 29, 7, accent);
        drawRect(49, panelY + 31, 25, 25, sf::Color(18, 39, 59));
        drawRect(59, panelY + 36, 6, 16, white);
        drawRect(54, panelY + 41, 16, 6, white);
        break;
    case simulation::EventType::PoliceRaid:
        drawRect(48, panelY + 30, 27, 25, accent);
        drawRect(53, panelY + 35, 17, 15, sf::Color(18, 39, 59));
        drawRect(59, panelY + 37, 5, 11, white);
        drawRect(56, panelY + 40, 11, 5, white);
        break;
    case simulation::EventType::FootballHooligans:
        drawRect(50, panelY + 31, 26, 26, white);
        drawRect(59, panelY + 32, 8, 8, accent);
        drawRect(52, panelY + 43, 8, 8, accent);
        drawRect(67, panelY + 46, 7, 8, accent);
        break;
    case simulation::EventType::Epidemic:
        drawRect(55, panelY + 36, 17, 17, accent);
        drawRect(60, panelY + 28, 6, 8, white);
        drawRect(60, panelY + 53, 6, 8, white);
        drawRect(47, panelY + 42, 8, 6, white);
        drawRect(72, panelY + 42, 8, 6, white);
        drawRect(60, panelY + 41, 6, 6, sf::Color(30, 68, 45));
        break;
    }
    drawPixelText("EVENTO DEL DIA", 99, panelY + 17, accent);
    drawPixelText(eventLabel(event.type), 99, panelY + 29, white);
    drawPixelText(subtitle, 99, panelY + 43, pale);
    drawPixelText("LLEGADAS EXTRA +" +
                      std::to_string(event.additionalPatients),
                  99, panelY + 58, accent);
    drawPixelText("ENTER/CLIC: CONTINUAR", 99, panelY + 73, white);
}

void GraphicalApp::updateLiveSimulation(float deltaSeconds) {
    if (!liveRunning_ || livePaused_) return;
    if (showingTeamPanel_) return;
    const float simulationDelta =
        deltaSeconds * liveSpeeds[liveSpeedIndex_];
    if (showingEventCard_) {
        eventCardElapsed_ += simulationDelta;
        if (eventCardElapsed_ >= 3.6f) showingEventCard_ = false;
        return;
    }
    if (showingDaySummary_) {
        daySummaryElapsed_ += simulationDelta;
        return;
    }
    if (gameFinished_) return;
    liveElapsed_ += simulationDelta;
    if (!liveReport_ && liveElapsed_ >= patientIntakeDuration) {
        resolveLiveTurn();
    } else if (liveReport_ &&
               liveElapsed_ >=
                   patientIntakeDuration + treatmentAnimationDuration) {
        if (liveReport_->shift == 2) {
            showingDaySummary_ = true;
            daySummaryElapsed_ = 0.f;
        } else {
            liveReport_.reset();
            liveElapsed_ = 0.f;
            beginCurrentTurn();
            livePatients_ = preview_ ? preview_->patients
                                     : std::vector<simulation::PatientCase>{};
        }
    }
}

void GraphicalApp::startLiveSimulation() {
    if (!simulation_ || liveRunning_ || gameFinished_) return;
    if (!preview_ && !simulation_->isTurnPrepared()) {
        preview_ = simulation_->beginTurn();
        showingEventCard_ = preview_->shift == 1;
        eventCardElapsed_ = 0.f;
        liveArrivalStartIndex_ =
            preview_->patients.size() -
            std::min(preview_->patients.size(),
                     static_cast<std::size_t>(preview_->newArrivals));
    }
    if (!preview_) return;
    liveMode_ = true;
    liveRunning_ = true;
    livePaused_ = false;
    dailyExpenses_ += pendingManagementExpenses_;
    pendingManagementExpenses_ = 0.0;
    liveElapsed_ = 0.f;
    livePatients_ = preview_->patients;
    liveReport_.reset();
    notice_.clear();
}

void GraphicalApp::cycleLiveSpeed(int direction) {
    const int count = static_cast<int>(liveSpeeds.size());
    liveSpeedIndex_ = (liveSpeedIndex_ + direction + count) % count;
}

void GraphicalApp::continueAfterDaySummary() {
    showingDaySummary_ = false;
    showingTeamPanel_ = false;
    daySummaryElapsed_ = 0.f;
    if (gameFinished_) {
        liveRunning_ = false;
        return;
    }
    dailyArrivals_ = 0;
    dailyTreated_ = 0;
    dailyWaiting_ = 0;
    dailyRejected_ = 0;
    dailyLost_ = 0;
    dailyIncome_ = 0.0;
    dailyExpenses_ = pendingManagementExpenses_;
    pendingManagementExpenses_ = 0.0;
    liveReport_.reset();
    liveElapsed_ = 0.f;
    beginCurrentTurn();
    livePatients_ = preview_ ? preview_->patients
                             : std::vector<simulation::PatientCase>{};
}

void GraphicalApp::resolveLiveTurn() {
    if (!simulation_ || !preview_ || gameFinished_) return;
    livePatients_ = preview_->patients;
    if (preview_->shift == 2) {
        plan_.rejectUnservedPatients = true;
    }
    liveReport_ = simulation_->resolveTurn(plan_);
    lastReport_ = liveReport_;
    summaryDay_ = liveReport_->day;
    dailyArrivals_ += liveReport_->newArrivals;
    dailyTreated_ += static_cast<int>(liveReport_->treatedPatientIds.size());
    dailyWaiting_ = static_cast<int>(liveReport_->waitingPatientIds.size());
    dailyRejected_ += static_cast<int>(liveReport_->rejectedPatientIds.size());
    dailyLost_ += static_cast<int>(liveReport_->lostPatientIds.size());
    dailyIncome_ += liveReport_->income;
    dailyExpenses_ += liveReport_->expenses;
    for (const simulation::PatientCase& patient : preview_->patients) {
        if (std::find(liveReport_->treatedPatientIds.begin(),
                      liveReport_->treatedPatientIds.end(),
                      patient.patient.getid()) !=
            liveReport_->treatedPatientIds.end()) {
            dailyTreatedCases_.push_back(patient);
            recordPatientOutcome(patient, "ATENDIDO", liveReport_->day,
                                 liveReport_->shift);
        } else if (std::find(liveReport_->rejectedPatientIds.begin(),
                             liveReport_->rejectedPatientIds.end(),
                             patient.patient.getid()) !=
                   liveReport_->rejectedPatientIds.end()) {
            recordPatientOutcome(patient, "RECHAZADO", liveReport_->day,
                                 liveReport_->shift);
        } else if (std::find(liveReport_->lostPatientIds.begin(),
                             liveReport_->lostPatientIds.end(),
                             patient.patient.getid()) !=
                   liveReport_->lostPatientIds.end()) {
            const auto lostCase = std::find_if(
                liveReport_->lostPatients.begin(), liveReport_->lostPatients.end(),
                [&patient](const simulation::PatientCase& lost) {
                    return lost.patient.getid() == patient.patient.getid();
                });
            recordPatientOutcome(lostCase == liveReport_->lostPatients.end()
                                     ? patient
                                     : *lostCase,
                                 "MORGUE", liveReport_->day,
                                 liveReport_->shift);
        }
    }
    dailyLostCases_.insert(dailyLostCases_.end(),
                           liveReport_->lostPatients.begin(),
                           liveReport_->lostPatients.end());
    preview_.reset();
    plan_ = {};
    if (simulation_->isGameOver()) {
        gameFinished_ = true;
        std::error_code ignored;
        std::filesystem::remove(savePath_, ignored);
        notice_ = "HOSPITAL CERRADO";
        if (liveReport_->shift == 2) {
            showingDaySummary_ = true;
            daySummaryElapsed_ = 0.f;
        }
        return;
    }
    if (!saveProgress()) {
        notice_ = "NO SE PUDO GUARDAR LA PARTIDA";
    }
}

void GraphicalApp::startAmbientMusic() {
#ifdef EM_TYCOON_WITH_AUDIO
    try {
        constexpr unsigned int sampleRate = 22050;
        constexpr float duration = 12.f;
        constexpr float twoPi = 6.28318530718f;
        const std::size_t sampleCount =
            static_cast<std::size_t>(sampleRate * duration);
        std::vector<std::int16_t> samples(sampleCount);
        for (std::size_t index = 0; index < sampleCount; ++index) {
            const float time = static_cast<float>(index) / sampleRate;
            const float fade =
                std::min({1.f, time / 0.8f, (duration - time) / 0.8f});
            const float drift =
                1.f + 0.006f * std::sin(twoPi * time / duration);
            const float chord =
                std::sin(twoPi * 110.f * drift * time) * 0.30f +
                std::sin(twoPi * 164.81f * drift * time) * 0.22f +
                std::sin(twoPi * 220.f * drift * time) * 0.16f +
                std::sin(twoPi * 261.63f * drift * time) * 0.10f;
            const float sample = chord * fade * 0.16f;
            samples[index] = static_cast<std::int16_t>(sample * 32767.f);
        }
        if (ambientBuffer_.loadFromSamples(samples.data(), samples.size(), 1,
                                           sampleRate,
                                           {sf::SoundChannel::Mono})) {
            ambientSound_ = std::make_unique<sf::Sound>(ambientBuffer_);
            ambientSound_->setVolume(16.f);
            ambientSound_->setLooping(true);
            ambientSound_->play();
        }
    } catch (const std::exception& error) {
        ambientSound_.reset();
        std::cerr << "Musica ambiental desactivada: " << error.what() << '\n';
    } catch (...) {
        ambientSound_.reset();
        std::cerr << "Musica ambiental desactivada por un error inesperado.\n";
    }
#endif
}

void GraphicalApp::drawHospitalScene(float animationTime) {
    drawRect(8, 55, 88, 49, sf::Color(21, 76, 91));
    drawRect(99, 55, 142, 49, sf::Color(33, 73, 91));
    drawRect(244, 55, 68, 49, sf::Color(67, 52, 75));
    drawRect(8, 55, 88, 1, sf::Color(94, 225, 233));
    drawRect(99, 55, 142, 1, sf::Color(91, 192, 246));
    drawRect(244, 55, 68, 1, sf::Color(241, 118, 153));
    drawPixelText("PASILLO", 14, 58, sf::Color(140, 238, 235));
    drawPixelText("CONSULTA", 105, 58, sf::Color(141, 213, 255));
    drawPixelText("SALIDA", 250, 58, sf::Color(255, 177, 193));
    for (int tile = 0; tile < 5; ++tile) {
        drawRect(12 + tile * 16, 69, 13, 32,
                 tile % 2 == 0 ? sf::Color(28, 95, 108)
                               : sf::Color(25, 85, 101));
    }
    drawRect(101, 69, 138, 32, sf::Color(22, 52, 70));
    drawRect(109, 82, 29, 12, sf::Color(121, 169, 186));
    drawRect(109, 79, 9, 5, sf::Color(180, 224, 229));
    drawRect(108, 94, 31, 3, sf::Color(180, 224, 229));
    drawRect(154, 70, 76, 29, sf::Color(15, 39, 53));
    drawRect(246, 69, 64, 32, sf::Color(48, 38, 57));

    const auto& patients = preview_ ? preview_->patients
                                    : simulation_->getWaitingPatients();
    const int visible = std::min(4, static_cast<int>(patients.size()));
    for (int index = 0; index < visible; ++index) {
        const float sway = std::sin(animationTime * 3.3f + index) * 1.5f;
        const float x = 17.f + index * 17.f +
                        std::fmod(animationTime * (5.f + index), 7.f);
        const float y = 76.f + sway;
        drawPatientSprite(x, y, triageColor(patients[index].getTriageColor()));
    }
    drawPixelText(std::to_string(patients.size()) + " EN ESPERA", 13, 96,
                  sf::Color(223, 249, 237));

    int doctorCount = 0;
    int nurseCount = 0;
    int doctorLevel = 1;
    for (const core::StaffMember& member : simulation_->getStaff()) {
        if (member.getRole() == core::StaffRole::Doctor) {
            ++doctorCount;
            doctorLevel = std::max(doctorLevel, member.getEffectiveLevel());
        } else {
            ++nurseCount;
        }
    }
    for (int index = 0; index < std::min(3, doctorCount); ++index) {
        const float bob = std::sin(animationTime * 3.f + index * 1.7f) * 1.2f;
        drawDoctorSprite(159.f + index * 23.f, 72.f + bob, doctorLevel);
    }
    if (nurseCount > 0) drawNurseSprite(219.f, 76.f);
    drawPatientSprite(139.f, 84.f + std::sin(animationTime * 2.5f) * 0.7f,
                     sf::Color(248, 192, 138));
    const float heart = std::sin(animationTime * 5.f);
    drawRect(169, 77, 2, heart > 0.3f ? 5 : 2, sf::Color(255, 95, 119));

    const std::size_t treated = lastReport_ ? lastReport_->treatedPatientIds.size() : 0;
    const std::size_t lost = lastReport_ ? lastReport_->lostPatientIds.size() : 0;
    drawRect(251, 74, 23, 22, sf::Color(24, 87, 74));
    drawRect(279, 74, 23, 22, sf::Color(113, 43, 61));
    drawRect(258, 78, 9, 2, sf::Color(118, 245, 168));
    drawRect(261, 75, 3, 8, sf::Color(118, 245, 168));
    drawRect(286, 78, 9, 2, sf::Color(255, 114, 141));
    drawRect(289, 75, 3, 8, sf::Color(255, 114, 141));
    drawPixelText(std::to_string(treated), 259, 87, white);
    drawPixelText(std::to_string(lost), 287, 87, white);
    drawPixelText("ALTA", 253, 98, sf::Color(118, 245, 168));
    drawPixelText("MORGUE", 276, 98, sf::Color(255, 142, 164));
}

void GraphicalApp::drawHospitalBuilding(float x, float y) {
    drawRect(x + 4, y + 8, 73, 61, sf::Color(5, 11, 21));
    drawRect(x + 1, y + 4, 73, 61, sf::Color(193, 207, 208));
    drawRect(x, y, 75, 7, red);
    drawRect(x + 5, y + 11, 65, 2, white);
    for (int column = 0; column < 3; ++column) {
        for (int row = 0; row < 2; ++row) {
            drawRect(x + 8 + column * 20, y + 20 + row * 17, 10, 9,
                     sf::Color(39, 101, 139));
            drawRect(x + 12 + column * 20, y + 20 + row * 17, 2, 9,
                     sf::Color(178, 221, 231));
        }
    }
    drawRect(x + 29, y + 43, 16, 22, sf::Color(39, 54, 71));
    drawRect(x + 35, y + 50, 4, 15, sf::Color(220, 225, 214));
    drawRect(x + 32, y + 55, 10, 4, red);
    drawRect(x + 31, y + 4, 13, 24, red);
    drawRect(x + 35, y + 7, 5, 18, white);
    drawRect(x + 33, y + 13, 9, 5, white);
    drawRect(x + 3, y + 65, 69, 3, sf::Color(70, 91, 107));
}

void GraphicalApp::drawDoctorSprite(float x, float y, int level) {
    const sf::Color uniform = level >= 5 ? doctorLevelBlue
                              : level >= 3 ? sf::Color(34, 82, 171)
                                           : doctorBlue;
    drawRect(x, y + 17, 16, 3, sf::Color(4, 12, 19, 105));
    drawRect(x + 4, y, 8, 5, skin);
    drawRect(x + 3, y, 10, 2, doctorLevelBlue);
    drawRect(x + 2, y + 5, 12, 8, uniform);
    drawRect(x + 1, y + 7, 3, 7, doctorLevelBlue);
    drawRect(x + 12, y + 7, 3, 7, doctorLevelBlue);
    drawRect(x + 5, y + 6, 2, 5, white);
    drawRect(x + 4, y + 7, 4, 2, white);
    drawRect(x + 4, y + 13, 4, 5, doctorLevelBlue);
    drawRect(x + 9, y + 13, 4, 5, doctorLevelBlue);
}

void GraphicalApp::drawNurseSprite(float x, float y) {
    drawRect(x, y + 17, 16, 3, sf::Color(4, 12, 19, 105));
    drawRect(x + 4, y, 8, 5, skin);
    drawRect(x + 3, y, 10, 2, sf::Color(105, 75, 58));
    drawRect(x + 2, y + 5, 12, 8, nurseSkyBlue);
    drawRect(x + 1, y + 7, 3, 7, sf::Color(46, 145, 201));
    drawRect(x + 12, y + 7, 3, 7, sf::Color(46, 145, 201));
    drawRect(x + 6, y + 7, 4, 2, white);
    drawRect(x + 7, y + 6, 2, 4, white);
    drawRect(x + 4, y + 13, 4, 5, sf::Color(37, 105, 158));
    drawRect(x + 9, y + 13, 4, 5, sf::Color(37, 105, 158));
}

void GraphicalApp::drawMiniStaffSprite(float x, float y, core::StaffRole role) {
    const sf::Color uniform =
        role == core::StaffRole::Doctor ? doctorBlue : nurseSkyBlue;
    const sf::Color outline(9, 18, 28);
    drawRect(x + 1, y + 14, 13, 2, sf::Color(4, 10, 18, 150));
    drawRect(x + 4, y, 6, 4, skin);
    drawRect(x + 3, y, 8, 2, role == core::StaffRole::Doctor
                                     ? doctorLevelBlue
                                     : sf::Color(105, 75, 58));
    drawRect(x + 3, y + 4, 8, 7, uniform);
    drawRect(x + 1, y + 5, 3, 6, outline);
    drawRect(x + 10, y + 5, 3, 6, outline);
    drawRect(x + 4, y + 11, 3, 4, outline);
    drawRect(x + 8, y + 11, 3, 4, outline);
    drawRect(x + 6, y + 5, 2, 4, white);
}

void GraphicalApp::drawPatientSprite(float x, float y, sf::Color color,
                                     float animationTime, bool walking) {
    const bool leftStep = walking && std::sin(animationTime * 13.f) >= 0.f;
    const bool rightStep = walking && !leftStep;
    const float bob = walking ? std::abs(std::sin(animationTime * 13.f)) : 0.f;
    drawRect(x + 1, y + 16, 13, 2, sf::Color(4, 12, 19, 105));
    drawRect(x + 4, y - bob, 7, 5, skin);
    drawRect(x + 3, y + 5 - bob, 9, 7, color);
    drawRect(x + 1, y + 7 - bob, 3, 5, sf::Color(39, 69, 89));
    drawRect(x + 11, y + 7 - bob, 3, 5, sf::Color(39, 69, 89));
    drawRect(x + 4, y + 12 - (leftStep ? 1.f : 0.f), 3, 5,
             sf::Color(29, 48, 66));
    drawRect(x + 9, y + 12 - (rightStep ? 1.f : 0.f), 3, 5,
             sf::Color(29, 48, 66));
}

void GraphicalApp::drawButton(float x, float y, float width, float height,
                              const std::string& label, bool enabled,
                              bool selected) {
    const sf::Vector2i mousePixel = sf::Mouse::getPosition(window_);
    const sf::Vector2f mouse = window_.mapPixelToCoords(mousePixel);
    const bool hovered = contains(mouse.x, mouse.y, x, y, width, height);
    const bool highlighted = selected || (enabled && hovered);
    const float pulse = highlighted
                            ? 0.5f + 0.5f * std::sin(
                                  animationClock_.getElapsedTime().asSeconds() * 5.f)
                            : 0.f;
    drawRect(x + 2, y + 2, width, height, sf::Color(4, 10, 18));
    drawRect(x, y, width, height,
             highlighted ? sf::Color(31, 57 + static_cast<std::uint8_t>(pulse * 12),
                                     78 + static_cast<std::uint8_t>(pulse * 18))
                         : panel);
    const sf::Color border = enabled
                                 ? (highlighted ? white : red)
                                 : disabled;
    drawRect(x, y, width, 1, border);
    drawRect(x, y + height - 1, width, 1, border);
    drawRect(x, y, 1, height, border);
    drawRect(x + width - 1, y, 1, height, border);
    const float textWidth = static_cast<float>(label.size() * 6);
    const float textX = x + std::max(3.f, (width - textWidth) / 2.f);
    drawPixelText(label, textX, y + (height - 7) / 2.f,
                  enabled ? (highlighted ? white : pale) : disabled);
}

void GraphicalApp::drawPixelText(const std::string& text, float x, float y,
                                 sf::Color color, unsigned int scale) {
    if (scale == 0) return;
    float cursor = x;
    for (const char character : text) {
        const auto rows = glyph(character);
        for (std::size_t row = 0; row < rows.size(); ++row) {
            for (unsigned int column = 0; column < 5; ++column) {
                if ((rows[row] & (1u << (4u - column))) != 0) {
                    drawRect(cursor + static_cast<float>(column * scale),
                             y + static_cast<float>(row * scale),
                             static_cast<float>(scale),
                             static_cast<float>(scale), color);
                }
            }
        }
        cursor += static_cast<float>(6 * scale);
    }
}

void GraphicalApp::drawRect(float x, float y, float width, float height,
                            sf::Color color) {
    sf::RectangleShape rectangle({width, height});
    rectangle.setPosition({x, y});
    rectangle.setFillColor(color);
    window_.draw(rectangle);
}

void GraphicalApp::cycleSupply(int direction) {
    const int count = static_cast<int>(supplyTypes.size());
    selectedSupply_ = (selectedSupply_ + direction + count) % count;
    notice_.clear();
}

void GraphicalApp::cycleMachine(int direction) {
    const int count = static_cast<int>(machineTypes.size());
    selectedMachine_ = (selectedMachine_ + direction + count) % count;
    notice_.clear();
}

void GraphicalApp::cycleDoctorGrade(int direction) {
    const int count = static_cast<int>(doctorGrades.size());
    selectedDoctorGrade_ = (selectedDoctorGrade_ + direction + count) % count;
    notice_.clear();
}

void GraphicalApp::cycleStaff(int direction) {
    if (!simulation_ || simulation_->getStaff().empty()) return;
    const int count = static_cast<int>(simulation_->getStaff().size());
    selectedStaffIndex_ =
        static_cast<std::size_t>((static_cast<int>(selectedStaffIndex_) +
                                  direction + count) % count);
    notice_.clear();
}

void GraphicalApp::hireSelectedDoctor() {
    if (!simulation_) return;
    const core::StaffGrade grade = doctorGrades[selectedDoctorGrade_];
    const int cost = simulation_->hireCost(core::StaffRole::Doctor, grade);
    if (simulation_->getFunds() < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA CONTRATAR";
        return;
    }
    if (simulation_->hireStaff(core::StaffRole::Doctor, grade)) {
        pendingManagementExpenses_ += cost;
        saveProgress();
        notice_ = "MEDICO CONTRATADO POR $" + std::to_string(cost);
    } else {
        notice_ = "FONDOS INSUFICIENTES PARA CONTRATAR";
    }
}

void GraphicalApp::upgradeSelectedStaff() {
    if (!simulation_ || simulation_->getStaff().empty()) return;
    selectedStaffIndex_ %= simulation_->getStaff().size();
    const core::StaffMember& member =
        simulation_->getStaff()[selectedStaffIndex_];
    const int cost = simulation_->upgradeCost(member.getId());
    if (cost == 0) {
        notice_ = "EL PERSONAL YA ESTA EN NIVEL MAXIMO";
    } else if (simulation_->getFunds() < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA ENTRENAR";
    } else if (simulation_->upgradeStaff(member.getId())) {
        pendingManagementExpenses_ += cost;
        saveProgress();
        notice_ = "PERSONAL MEJORADO POR $" + std::to_string(cost);
    } else {
        notice_ = "NO SE PUDO MEJORAR AL PERSONAL";
    }
}

void GraphicalApp::toggleSelectedStaffDuty() {
    if (!simulation_ || simulation_->getStaff().empty()) return;
    selectedStaffIndex_ %= simulation_->getStaff().size();
    const core::StaffMember& member =
        simulation_->getStaff()[selectedStaffIndex_];
    const bool putOnDuty = !member.isOnDuty();
    const int staffId = member.getId();
    if (!simulation_->setStaffOnDuty(staffId, putOnDuty)) {
        notice_ = "NO SE PUDO CAMBIAR EL TURNO DEL PERSONAL";
        return;
    }
    saveProgress();
    notice_ = putOnDuty ? "PERSONAL ACTIVADO PARA EL SIGUIENTE TURNO"
                        : "PERSONAL DESCANSARA EL SIGUIENTE TURNO";
}

void GraphicalApp::upgradeSelectedMachine() {
    if (!simulation_) return;
    const core::MachineType machine = machineTypes[selectedMachine_];
    const int cost = simulation_->machineUpgradeCost(machine);
    if (cost > 0 && simulation_->getFunds() < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA MEJORAR";
        return;
    }
    if (simulation_->upgradeMachine(machine)) {
        pendingManagementExpenses_ += cost;
        saveProgress();
        notice_ = std::string(machineLabels[selectedMachine_]) +
                  " MEJORADO POR $" + std::to_string(cost);
    } else {
        notice_ = cost == 0 ? "EQUIPO EN NIVEL MAXIMO"
                            : "FONDOS INSUFICIENTES PARA MEJORAR";
    }
}

void GraphicalApp::buySelectedSupply() {
    if (!simulation_) return;
    const core::SupplyType supply = supplyTypes[selectedSupply_];
    const int cost = simulation::Simulation::supplyPrice(supply);
    const core::Resources& resources = simulation_->getResources();
    if (simulation_->getFunds() < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA INSUMOS";
    } else if (!resources.canStoreSupply(1)) {
        notice_ = "ALMACEN LLENO";
    } else if (!simulation_->purchaseSupply(supply, 1)) {
        notice_ = "NO SE PUDO COMPRAR EL INSUMO";
    } else {
        pendingManagementExpenses_ += cost;
        saveProgress();
        notice_ = std::string(supplyLabels[selectedSupply_]) +
                  " +1 EN EL ALMACEN";
    }
}

void GraphicalApp::recordPatientOutcome(const simulation::PatientCase& patient,
    const std::string& outcome, int day,
                                        int shift) {
    const int patientId = patient.patient.getid();
    std::ostringstream injuryList;
    for (std::size_t index = 0; index < patient.patient.getInjuries().size();
         ++index) {
        const core::Injury& injury = patient.patient.getInjuries()[index];
        if (index > 0) injuryList << "/";
        injuryList << core::toString(injury.gettypeinjury()) << "("
                   << injury.getseverity() << ")";
    }
    std::ostringstream value;
    value << std::quoted(patient.patient.getname()) << ' '
          << std::quoted(outcome) << ' ' << day << ' ' << shift << ' '
          << std::quoted(core::toString(patient.getTriageColor())) << ' '
          << std::quoted(injuryList.str()) << ' ' << patientId;
    const std::string serialized = value.str();
    const int recordKey =
        patientRecordOrder_.empty() ? 1 : patientRecordOrder_.back() + 1;
    patientHistory_.insert(recordKey, serialized);
    patientRecordOrder_.push_back(recordKey);
    savePatientRecord(recordKey, patientId, serialized);
}

void GraphicalApp::savePatientRecord(int recordKey, int patientId,
                                     const std::string& value) const {
    std::error_code error;
    std::filesystem::create_directories(historyPath_.parent_path(), error);
    if (error) {
        std::cerr << "No se pudo crear el directorio del historial: "
                  << error.message() << '\n';
        return;
    }
    std::ofstream output(historyPath_, std::ios::app);
    if (!output || !(output << recordKey << ' ' << patientId << ' ' << value
                            << '\n')) {
        std::cerr << "No se pudo guardar el registro del paciente #"
                  << patientId << ".\n";
    }
}

sf::Color GraphicalApp::triageColor(core::TriageColor color) {
    switch (color) {
    case core::TriageColor::Yellow: return sf::Color(246, 211, 70);
    case core::TriageColor::Orange: return sf::Color(244, 137, 48);
    case core::TriageColor::Red: return sf::Color(223, 48, 57);
    case core::TriageColor::Black: return sf::Color(28, 30, 38);
    }
    return white;
}

std::string GraphicalApp::eventLabel(simulation::EventType type) {
    switch (type) {
    case simulation::EventType::Routine: return "DIA HABITUAL";
    case simulation::EventType::TrafficAccident: return "ACCIDENTE MULTIPLE";
    case simulation::EventType::UniversityFight: return "PELEA UNIVERSITARIA";
    case simulation::EventType::DomesticDispute: return "VIOLENCIA DE PAREJA";
    case simulation::EventType::AttemptedMurder: return "INTENTO DE HOMICIDIO";
    case simulation::EventType::PoliceRaid: return "REDADA CON HERIDOS";
    case simulation::EventType::FootballHooligans: return "ALTERCADO EN FUTBOL";
    case simulation::EventType::Epidemic: return "BROTE EPIDEMICO";
    }
    return "EVENTO";
}
