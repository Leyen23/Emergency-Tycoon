#include "game/GraphicalApp.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <string_view>
#include <vector>

namespace {

constexpr float canvasWidth = 320.f;
constexpr float canvasHeight = 180.f;
constexpr std::array<float, 3> liveSpeeds = {0.5f, 1.f, 2.f};
constexpr std::array<unsigned int, 3> windowScales = {3, 4, 5};
constexpr std::array<std::string_view, 3> windowLabels = {
    "960 X 540", "1280 X 720", "1600 X 900"};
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

const sf::Color navy(8, 19, 34);
const sf::Color navyLight(15, 36, 58);
const sf::Color panel(18, 39, 59);
const sf::Color panelHighlight(31, 57, 78);
const sf::Color red(219, 45, 55);
const sf::Color redDark(132, 31, 42);
const sf::Color white(241, 244, 238);
const sf::Color pale(185, 201, 209);
const sf::Color disabled(104, 119, 127);
const sf::Color doctorBlue(47, 117, 218);
const sf::Color doctorLevelBlue(20, 61, 142);
const sf::Color nurseSkyBlue(93, 194, 244);
const sf::Color skin(238, 183, 137);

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
      settingsPath_("out/settings.cfg") {
    loadSettings();
    applyWindowSettings();
    startAmbientMusic();

    if (hasSavedGame()) {
        auto saved = std::make_unique<simulation::Simulation>(seed_);
        std::ifstream input(savePath_);
        if (input && saved->load(input)) {
            simulation_ = std::move(saved);
            notice_ = "PARTIDA GUARDADA DISPONIBLE";
        } else {
            std::error_code ignored;
            std::filesystem::remove(savePath_, ignored);
            notice_ = "ARCHIVO DE PARTIDA INVALIDO";
        }
    }
}

int GraphicalApp::run() {
    sf::Clock frameClock;
    while (window_.isOpen()) {
        while (const std::optional<sf::Event> event = window_.pollEvent()) {
            handleEvent(*event);
        }
        if (!window_.isOpen()) break;
        updateLiveSimulation(frameClock.restart().asSeconds());
        draw();
    }
    return 0;
}

void GraphicalApp::loadSettings() {
    std::ifstream input(settingsPath_);
    if (input) {
        int resolution = 0;
        bool fullscreen = false;
        if (input >> resolution >> fullscreen && resolution >= 0 && resolution < 3) {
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
            (static_cast<int>(desktopSize.x) -
             static_cast<int>(windowSize.x)) / 2,
            (static_cast<int>(desktopSize.y) -
             static_cast<int>(windowSize.y)) / 2});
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
            if (screen_ == Screen::Game) returnToMenu();
            else if (screen_ == Screen::Settings) screen_ = Screen::MainMenu;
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
        } else if (screen_ == Screen::Settings) {
            if (key->code == sf::Keyboard::Key::Left ||
                key->code == sf::Keyboard::Key::Right) {
                if (settingsSelection_ == 0) {
                    const int direction = key->code == sf::Keyboard::Key::Left ? -1 : 1;
                    settings_.resolutionIndex =
                        (settings_.resolutionIndex + direction + 3) % 3;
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
            if (liveRunning_ && (key->code == sf::Keyboard::Key::Space ||
                                 key->code == sf::Keyboard::Key::Enter)) {
                livePaused_ = !livePaused_;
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
        if (contains(x, y, 129, 49, 165, 15)) activateMenuOption(0);
        else if (contains(x, y, 129, 71, 165, 15)) activateMenuOption(1);
        else if (contains(x, y, 129, 93, 165, 15)) activateMenuOption(2);
        else if (contains(x, y, 129, 115, 165, 15)) activateMenuOption(3);
        return;
    }
    if (screen_ == Screen::Settings) {
        if (contains(x, y, 88, 75, 24, 14) || contains(x, y, 214, 75, 24, 14)) {
            const int direction = x < 150 ? -1 : 1;
            settings_.resolutionIndex =
                (settings_.resolutionIndex + direction + 3) % 3;
            settingsSelection_ = 0;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 94, 102, 152, 14)) {
            settingsSelection_ = 1;
            settings_.fullscreen = !settings_.fullscreen;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 105, 132, 110, 14)) {
            screen_ = Screen::MainMenu;
        }
        return;
    }
    if (screen_ != Screen::Game) return;
    if (gameFinished_) {
        if (contains(x, y, 90, 133, 140, 18)) returnToMenu();
        return;
    }
    if (liveRunning_) {
        if (contains(x, y, 223, 32, 43, 14)) {
            cycleLiveSpeed(1);
        } else if (contains(x, y, 273, 32, 39, 14)) {
            livePaused_ = !livePaused_;
        }
        return;
    }
    if (contains(x, y, 8, 118, 13, 13)) {
        cycleDoctorGrade(-1);
    } else if (contains(x, y, 22, 118, 179, 13)) {
        hireSelectedDoctor();
    } else if (contains(x, y, 204, 118, 13, 13)) {
        cycleDoctorGrade(1);
    } else if (contains(x, y, 224, 118, 88, 13)) {
        if (liveMode_) startLiveSimulation();
        else resolveCurrentTurn();
    } else if (contains(x, y, 8, 137, 13, 13)) {
        cycleMachine(-1);
    } else if (contains(x, y, 22, 137, 162, 13)) {
        cycleMachine(1);
    } else if (contains(x, y, 187, 137, 13, 13)) {
        cycleMachine(1);
    } else if (contains(x, y, 204, 137, 108, 13)) {
        upgradeSelectedMachine();
    } else if (contains(x, y, 8, 156, 13, 13)) {
        cycleSupply(-1);
    } else if (contains(x, y, 22, 156, 186, 13)) {
        cycleSupply(1);
    } else if (contains(x, y, 211, 156, 13, 13)) {
        cycleSupply(1);
    } else if (contains(x, y, 228, 156, 84, 13)) {
        queueSelectedSupply();
    }
}

void GraphicalApp::activateMenuOption(int option) {
    switch (option) {
    case 0: startNewGame(); break;
    case 1: continueGame(); break;
    case 2: screen_ = Screen::Settings; settingsSelection_ = 0; break;
    case 3: window_.close(); break;
    default: break;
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
    liveElapsed_ = 0.f;
    notice_.clear();
    saveProgress();
    screen_ = Screen::Game;
}

void GraphicalApp::continueGame() {
    if (!simulation_ && hasSavedGame()) {
        auto saved = std::make_unique<simulation::Simulation>(seed_);
        std::ifstream input(savePath_);
        if (!input || !saved->load(input)) {
            notice_ = "NO SE PUDO CARGAR LA PARTIDA";
            return;
        }
        simulation_ = std::move(saved);
        gameFinished_ = simulation_->isGameOver();
    }
    if (!simulation_ || gameFinished_) {
        notice_ = "NO HAY PARTIDA PARA CONTINUAR";
        return;
    }
    liveMode_ = true;
    liveRunning_ = false;
    livePaused_ = false;
    screen_ = Screen::Game;
}

void GraphicalApp::returnToMenu() {
    screen_ = Screen::MainMenu;
    liveMode_ = false;
    liveRunning_ = false;
    livePaused_ = false;
    notice_ = simulation_ && !gameFinished_
                  ? "PARTIDA EN PAUSA - CONTINUAR PARA RETOMAR"
                  : std::string{};
}

void GraphicalApp::beginCurrentTurn() {
    if (!simulation_ || simulation_->isTurnPrepared() || simulation_->isGameOver()) {
        return;
    }
    preview_ = simulation_->beginTurn();
    plan_ = {};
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

bool GraphicalApp::hasSavedGame() const {
    return std::filesystem::exists(savePath_);
}

void GraphicalApp::draw() {
    window_.clear(navy);
    drawBackground();
    drawHeader();
    switch (screen_) {
    case Screen::MainMenu: drawMainMenu(); break;
    case Screen::Settings: drawSettings(); break;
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
    drawHospitalBuilding(23, 52);
    drawDoctorSprite(45, 126);
    drawNurseSprite(83, 126);
    drawPixelText("DOCTOR", 32, 147, doctorBlue);
    drawPixelText("NURSE", 79, 147, nurseSkyBlue);

    const bool canContinue = (simulation_ && !gameFinished_) || hasSavedGame();
    drawButton(129, 49, 165, 15, "NUEVA PARTIDA", true, menuSelection_ == 0);
    drawButton(129, 71, 165, 15, "CONTINUAR", canContinue, menuSelection_ == 1);
    drawButton(129, 93, 165, 15, "CONFIGURACION", true, menuSelection_ == 2);
    drawButton(129, 115, 165, 15, "SALIR", true, menuSelection_ == 3);
    drawPixelText("BIENVENIDO A TU HOSPITAL", 129, 143, pale);
    drawPixelText("CONFIGURA Y OBSERVA", 129, 155, disabled);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
}

void GraphicalApp::drawSettings() {
    drawPixelText("CONFIGURACION", 82, 40, white, 2);
    drawPixelText("RESOLUCION PIXEL-PERFECT", 80, 58, pale);
    drawButton(88, 75, 24, 14, "<", true, settingsSelection_ == 0);
    drawButton(116, 75, 94, 14,
               std::string(windowLabels[settings_.resolutionIndex]), true,
               settingsSelection_ == 0);
    drawButton(214, 75, 24, 14, ">", true, settingsSelection_ == 0);
    drawButton(94, 102, 152, 14,
               settings_.fullscreen ? "PANTALLA: COMPLETA" : "PANTALLA: VENTANA",
               true, settingsSelection_ == 1);
    drawButton(105, 132, 110, 14, "VOLVER", true, settingsSelection_ == 2);
    drawPixelText("ESCALA ENTERA PARA CONSERVAR PIXELES", 43, 160, pale);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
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

    if (gameFinished_) {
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
        drawButton(273, 32, 39, 14, livePaused_ ? "SEGUIR" : "PAUSA",
                   true, livePaused_);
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
        if (livePaused_) drawPixelText("PAUSADO  ENTER/ESPACIO PARA SEGUIR",
                                       65, 177, white);
        else drawPixelText("IZQ/DER: VEL. ENTER: PAUSA ESC: MENU",
                           48, 177, pale);
        return;
    }
    drawHospitalScene(animationClock_.getElapsedTime().asSeconds());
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
    int pendingSupplyCost = 0;
    int pendingSupplyCount = 0;
    for (const simulation::PurchaseOrder& order : plan_.purchases) {
        pendingSupplyCost += simulation::Simulation::supplyPrice(order.supply) *
                             order.quantity;
        pendingSupplyCount += order.quantity;
    }

    drawPixelText("EQUIPO", 8, 108, sf::Color(103, 225, 242));
    drawPixelText("ALMACEN " + std::to_string(resources.getStorageUsed()) +
                      "/" + std::to_string(resources.getStorageCapacity()),
                  205, 108, pale);
    drawButton(8, 118, 13, 13, "<", true, false);
    drawButton(22, 118, 179, 13,
               std::string(doctorGradeLabels[selectedDoctorGrade_]) + " $" +
                   std::to_string(doctorCost),
               simulation_->getFunds() - pendingSupplyCost >= doctorCost, false);
    drawButton(204, 118, 13, 13, ">", true, false);
    drawButton(224, 118, 88, 13,
               liveMode_ ? "INICIAR" : "RESOLVER", true, true);

    const int machineLevel = resources.getmachine(machineTypes[selectedMachine_]);
    const std::string machineAction = machineLevel == 0 ? "INSTALAR $"
                                                         : "MEJORAR $";
    drawButton(8, 137, 13, 13, "<", true, false);
    drawButton(22, 137, 162, 13,
               std::string(machineLabels[selectedMachine_]) + " NIV " +
                   std::to_string(machineLevel), true, false);
    drawButton(187, 137, 13, 13, ">", true, false);
    drawButton(204, 137, 108, 13,
               machineCost > 0 ? machineAction + std::to_string(machineCost)
                               : "NIVEL MAXIMO",
               machineCost > 0 &&
                   simulation_->getFunds() - pendingSupplyCost >= machineCost,
               false);

    const core::SupplyType supply = supplyTypes[selectedSupply_];
    const int availableSupply = resources.getsupply(supply);
    const int queuedSupply = [&] {
        int count = 0;
        for (const simulation::PurchaseOrder& order : plan_.purchases) {
            if (order.supply == supply) count += order.quantity;
        }
        return count;
    }();
    const int supplyCost = simulation::Simulation::supplyPrice(supply);
    drawButton(8, 156, 13, 13, "<", true, false);
    drawButton(22, 156, 186, 13,
               std::string(supplyLabels[selectedSupply_]) + " " +
                   std::to_string(availableSupply) + " +" +
                   std::to_string(queuedSupply), true, false);
    drawButton(211, 156, 13, 13, ">", true, false);
    drawButton(228, 156, 84, 13,
               "COMPRAR $" + std::to_string(supplyCost),
               simulation_->getFunds() - pendingSupplyCost >= supplyCost &&
                   resources.canStoreSupply(pendingSupplyCount + 1),
               false);
    const std::string status = notice_.empty()
                                   ? (liveMode_
                                          ? "ENTER: INICIAR PRUEBA   ESC: MENU"
                                          : "ENTER: AVANZAR   ESC: MENU")
                                   : notice_;
    drawPixelText(status, 8, 173, pale);
}

void GraphicalApp::drawLiveHospitalScene(float animationTime) {
    drawRect(8, 72, 75, 86, sf::Color(21, 76, 91));
    drawRect(86, 72, 148, 86, sf::Color(33, 73, 91));
    drawRect(237, 72, 75, 86, sf::Color(48, 38, 57));
    drawRect(8, 72, 75, 1, sf::Color(94, 225, 233));
    drawRect(86, 72, 148, 1, sf::Color(91, 192, 246));
    drawRect(237, 72, 75, 1, sf::Color(241, 118, 153));
    drawPixelText("ESPERA", 19, 77, sf::Color(140, 238, 235));
    drawPixelText("CONSULTA", 111, 77, sf::Color(141, 213, 255));
    drawPixelText("SALIDA", 253, 77, sf::Color(255, 177, 193));
    for (int tile = 0; tile < 4; ++tile) {
        drawRect(12 + tile * 17, 96, 14, 58,
                 tile % 2 == 0 ? sf::Color(28, 95, 108)
                               : sf::Color(25, 85, 101));
    }
    drawRect(94, 99, 56, 36, sf::Color(22, 52, 70));
    drawRect(99, 120, 43, 9, sf::Color(121, 169, 186));
    drawRect(103, 114, 10, 8, sf::Color(180, 224, 229));
    drawRect(100, 130, 42, 3, sf::Color(180, 224, 229));
    drawRect(157, 94, 69, 58, sf::Color(15, 39, 53));
    drawRect(246, 100, 55, 49, sf::Color(35, 29, 46));
    drawRect(258, 118, 29, 23, sf::Color(24, 87, 74));
    drawRect(268, 123, 8, 2, sf::Color(118, 245, 168));
    drawRect(271, 120, 2, 8, sf::Color(118, 245, 168));
    drawPixelText("ALTA", 260, 143, sf::Color(118, 245, 168));
    drawRect(293, 118, 12, 23, sf::Color(113, 43, 61));
    drawRect(296, 123, 7, 2, sf::Color(255, 114, 141));
    drawRect(299, 120, 2, 8, sf::Color(255, 114, 141));

    int doctorCount = 0;
    int doctorLevel = 1;
    int nurseCount = 0;
    for (const core::StaffMember& member : simulation_->getStaff()) {
        if (member.getRole() == core::StaffRole::Doctor) {
            ++doctorCount;
            doctorLevel = std::max(doctorLevel, member.getEffectiveLevel());
        } else {
            ++nurseCount;
        }
    }
    for (int index = 0; index < std::min(2, doctorCount); ++index) {
        const float bob = std::sin(animationTime * 3.f + index) * 1.2f;
        drawDoctorSprite(170.f + index * 26.f, 111.f + bob, doctorLevel);
    }
    if (nurseCount > 0) drawNurseSprite(214.f, 126.f);

    const std::size_t visible = std::min<std::size_t>(6, livePatients_.size());
    for (std::size_t index = 0; index < visible; ++index) {
        const simulation::PatientCase& patient = livePatients_[index];
        const int id = patient.patient.getid();
        const float patientTime = liveElapsed_ - 1.7f -
                                  static_cast<float>(index) * 0.78f;
        float x = 16.f + static_cast<float>(index % 3) * 18.f;
        float y = 105.f + static_cast<float>(index % 3) * 15.f;
        const bool treated = liveReport_ &&
            std::find(liveReport_->treatedPatientIds.begin(),
                      liveReport_->treatedPatientIds.end(), id) !=
                liveReport_->treatedPatientIds.end();
        const bool lost = liveReport_ &&
            std::find(liveReport_->lostPatientIds.begin(),
                      liveReport_->lostPatientIds.end(), id) !=
                liveReport_->lostPatientIds.end();
        if (patientTime >= 0.f && patientTime < 1.5f) {
            const float progress = patientTime / 1.5f;
            x = 12.f + progress * 76.f;
            y = 103.f + static_cast<float>(index % 3) * 17.f;
        } else if (patientTime < 4.1f) {
            x = 102.f + static_cast<float>(index % 2) * 36.f;
            y = 106.f + static_cast<float>(index % 3) * 15.f;
        } else if (treated) {
            const float progress = std::clamp((patientTime - 4.1f) / 2.f,
                                              0.f, 1.f);
            x = 171.f + progress * 105.f;
            y = 105.f + static_cast<float>(index % 3) * 16.f;
        } else if (lost) {
            x = 282.f;
            y = 119.f;
        } else {
            x = 103.f + static_cast<float>(index % 2) * 28.f;
            y = 108.f + static_cast<float>(index % 3) * 15.f;
        }
        drawPatientSprite(x, y, triageColor(patient.getTriageColor()));
    }
    drawPixelText(std::to_string(livePatients_.size()), 63, 145,
                  sf::Color(223, 249, 237));
    drawPixelText("CAMAS", 105, 145, sf::Color(141, 213, 255));
}

void GraphicalApp::updateLiveSimulation(float deltaSeconds) {
    if (!liveRunning_ || livePaused_ || gameFinished_) return;
    liveElapsed_ += deltaSeconds * liveSpeeds[liveSpeedIndex_];
    if (!liveReport_ && liveElapsed_ >= 2.2f) {
        resolveLiveTurn();
    } else if (liveReport_ && liveElapsed_ >= 9.5f) {
        liveReport_.reset();
        liveElapsed_ = 0.f;
        beginCurrentTurn();
        livePatients_ = preview_ ? preview_->patients
                                 : std::vector<simulation::PatientCase>{};
    }
}

void GraphicalApp::startLiveSimulation() {
    if (!simulation_ || liveRunning_ || gameFinished_) return;
    if (!preview_ && !simulation_->isTurnPrepared()) {
        preview_ = simulation_->beginTurn();
    }
    if (!preview_) return;
    liveMode_ = true;
    liveRunning_ = true;
    livePaused_ = false;
    liveElapsed_ = 0.f;
    livePatients_ = preview_->patients;
    liveReport_.reset();
    notice_.clear();
}

void GraphicalApp::cycleLiveSpeed(int direction) {
    const int count = static_cast<int>(liveSpeeds.size());
    liveSpeedIndex_ = (liveSpeedIndex_ + direction + count) % count;
}

void GraphicalApp::resolveLiveTurn() {
    if (!simulation_ || !preview_ || gameFinished_) return;
    livePatients_ = preview_->patients;
    liveReport_ = simulation_->resolveTurn(plan_);
    lastReport_ = liveReport_;
    preview_.reset();
    plan_ = {};
    if (simulation_->isGameOver()) {
        gameFinished_ = true;
        std::error_code ignored;
        std::filesystem::remove(savePath_, ignored);
        notice_ = "HOSPITAL CERRADO";
        return;
    }
    if (!saveProgress()) {
        notice_ = "NO SE PUDO GUARDAR LA PARTIDA";
    }
}

void GraphicalApp::startAmbientMusic() {
#ifdef EM_TYCOON_WITH_AUDIO
    constexpr unsigned int sampleRate = 22050;
    constexpr float duration = 12.f;
    constexpr float twoPi = 6.28318530718f;
    const std::size_t sampleCount =
        static_cast<std::size_t>(sampleRate * duration);
    std::vector<std::int16_t> samples(sampleCount);
    for (std::size_t index = 0; index < sampleCount; ++index) {
        const float time = static_cast<float>(index) / sampleRate;
        const float fade = std::min({1.f, time / 0.8f, (duration - time) / 0.8f});
        const float drift = 1.f + 0.006f * std::sin(twoPi * time / duration);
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

void GraphicalApp::drawPatientSprite(float x, float y, sf::Color color) {
    drawRect(x + 4, y, 7, 5, skin);
    drawRect(x + 3, y + 5, 9, 7, color);
    drawRect(x + 1, y + 7, 3, 6, sf::Color(39, 69, 89));
    drawRect(x + 11, y + 7, 3, 6, sf::Color(39, 69, 89));
    drawRect(x + 4, y + 12, 3, 5, sf::Color(29, 48, 66));
    drawRect(x + 9, y + 12, 3, 5, sf::Color(29, 48, 66));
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

void GraphicalApp::hireSelectedDoctor() {
    if (!simulation_) return;
    const core::StaffGrade grade = doctorGrades[selectedDoctorGrade_];
    const int cost = simulation_->hireCost(core::StaffRole::Doctor, grade);
    int reservedForSupplies = 0;
    for (const simulation::PurchaseOrder& order : plan_.purchases) {
        reservedForSupplies += simulation::Simulation::supplyPrice(order.supply) *
                               order.quantity;
    }
    if (simulation_->getFunds() - reservedForSupplies < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA CONTRATAR";
        return;
    }
    if (simulation_->hireStaff(core::StaffRole::Doctor, grade)) {
        notice_ = "MEDICO CONTRATADO POR $" + std::to_string(cost);
    } else {
        notice_ = "FONDOS INSUFICIENTES PARA CONTRATAR";
    }
}

void GraphicalApp::upgradeSelectedMachine() {
    if (!simulation_) return;
    const core::MachineType machine = machineTypes[selectedMachine_];
    const int cost = simulation_->machineUpgradeCost(machine);
    int reservedForSupplies = 0;
    for (const simulation::PurchaseOrder& order : plan_.purchases) {
        reservedForSupplies += simulation::Simulation::supplyPrice(order.supply) *
                               order.quantity;
    }
    if (simulation_->getFunds() - reservedForSupplies < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA MEJORAR";
        return;
    }
    if (simulation_->upgradeMachine(machine)) {
        notice_ = std::string(machineLabels[selectedMachine_]) +
                  " MEJORADO POR $" + std::to_string(cost);
    } else {
        notice_ = cost == 0 ? "EQUIPO EN NIVEL MAXIMO"
                            : "FONDOS INSUFICIENTES PARA MEJORAR";
    }
}

void GraphicalApp::queueSelectedSupply() {
    if (!simulation_) return;
    const core::SupplyType supply = supplyTypes[selectedSupply_];
    int queuedCost = 0;
    int queuedQuantity = 0;
    for (const simulation::PurchaseOrder& order : plan_.purchases) {
        queuedCost += simulation::Simulation::supplyPrice(order.supply) *
                      order.quantity;
        queuedQuantity += order.quantity;
    }
    const int cost = simulation::Simulation::supplyPrice(supply);
    const core::Resources& resources = simulation_->getResources();
    if (simulation_->getFunds() - queuedCost < cost) {
        notice_ = "FONDOS INSUFICIENTES PARA INSUMOS";
    } else if (!resources.canStoreSupply(queuedQuantity + 1)) {
        notice_ = "ALMACEN LLENO";
    } else {
        plan_.purchases.push_back({supply, 1});
        notice_ = std::string(supplyLabels[selectedSupply_]) + " AGREGADO AL PEDIDO";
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
