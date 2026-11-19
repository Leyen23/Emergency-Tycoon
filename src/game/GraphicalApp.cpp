#include "game/GraphicalApp.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <string_view>

namespace {

constexpr float canvasWidth = 320.f;
constexpr float canvasHeight = 180.f;
constexpr int visiblePatientRows = 5;
constexpr std::array<unsigned int, 3> windowScales = {3, 4, 5};
constexpr std::array<std::string_view, 3> windowLabels = {
    "960 X 540", "1280 X 720", "1600 X 900"};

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
    while (window_.isOpen()) {
        while (const std::optional<sf::Event> event = window_.pollEvent()) {
            handleEvent(*event);
        }
        if (!window_.isOpen()) break;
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
            if (key->code == sf::Keyboard::Key::Up) movePatientSelection(-1);
            else if (key->code == sf::Keyboard::Key::Down) movePatientSelection(1);
            else if (key->code == sf::Keyboard::Key::T) {
                const int id = selectedPatientId();
                if (id > 0) {
                    plan_.rejectedPatientIds.erase(
                        std::remove(plan_.rejectedPatientIds.begin(),
                                    plan_.rejectedPatientIds.end(), id),
                        plan_.rejectedPatientIds.end());
                    if (std::find(plan_.treatmentOrder.begin(),
                                  plan_.treatmentOrder.end(), id) ==
                        plan_.treatmentOrder.end()) plan_.treatmentOrder.push_back(id);
                }
            } else if (key->code == sf::Keyboard::Key::R) {
                const int id = selectedPatientId();
                if (id > 0) {
                    plan_.treatmentOrder.erase(
                        std::remove(plan_.treatmentOrder.begin(),
                                    plan_.treatmentOrder.end(), id),
                        plan_.treatmentOrder.end());
                    if (std::find(plan_.rejectedPatientIds.begin(),
                                  plan_.rejectedPatientIds.end(), id) ==
                        plan_.rejectedPatientIds.end()) plan_.rejectedPatientIds.push_back(id);
                }
            } else if (key->code == sf::Keyboard::Key::Enter ||
                       key->code == sf::Keyboard::Key::Space) {
                resolveCurrentTurn();
            }
        }
    }
    if (const auto* mouse = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (mouse->button == sf::Mouse::Button::Left) {
            handleClick(window_.mapPixelToCoords(mouse->position));
        }
    }
    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (screen_ == Screen::Game && preview_) {
            const int maximum = std::max(
                0, static_cast<int>(preview_->patients.size()) - visiblePatientRows);
            patientScroll_ = std::clamp(
                patientScroll_ - static_cast<int>(wheel->delta), 0, maximum);
        }
    }
}

void GraphicalApp::handleClick(sf::Vector2f position) {
    const float x = position.x;
    const float y = position.y;
    if (screen_ == Screen::MainMenu) {
        if (contains(x, y, 129, 49, 165, 18)) activateMenuOption(0);
        else if (contains(x, y, 129, 72, 165, 18)) activateMenuOption(1);
        else if (contains(x, y, 129, 95, 165, 18)) activateMenuOption(2);
        else if (contains(x, y, 129, 118, 165, 18)) activateMenuOption(3);
        return;
    }
    if (screen_ == Screen::Settings) {
        if (contains(x, y, 88, 75, 24, 18) || contains(x, y, 214, 75, 24, 18)) {
            const int direction = x < 150 ? -1 : 1;
            settings_.resolutionIndex =
                (settings_.resolutionIndex + direction + 3) % 3;
            settingsSelection_ = 0;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 94, 102, 152, 18)) {
            settingsSelection_ = 1;
            settings_.fullscreen = !settings_.fullscreen;
            saveSettings();
            applyWindowSettings();
        } else if (contains(x, y, 105, 132, 110, 18)) {
            screen_ = Screen::MainMenu;
        }
        return;
    }
    if (screen_ != Screen::Game) return;
    if (gameFinished_) {
        if (contains(x, y, 90, 133, 140, 18)) returnToMenu();
        return;
    }
    if (!preview_) return;

    if (contains(x, y, 8, 58, 304, 86)) {
        const int row = static_cast<int>((y - 59) / 17);
        const int index = patientScroll_ + row;
        if (row >= 0 && row < visiblePatientRows &&
            index < static_cast<int>(preview_->patients.size())) {
            selectedPatientIndex_ = index;
        }
    } else if (contains(x, y, 7, 146, 78, 19)) {
        const int id = selectedPatientId();
        if (id > 0) {
            plan_.rejectedPatientIds.erase(
                std::remove(plan_.rejectedPatientIds.begin(),
                            plan_.rejectedPatientIds.end(), id),
                plan_.rejectedPatientIds.end());
            if (std::find(plan_.treatmentOrder.begin(), plan_.treatmentOrder.end(), id) ==
                plan_.treatmentOrder.end()) plan_.treatmentOrder.push_back(id);
        }
    } else if (contains(x, y, 89, 146, 63, 19)) {
        const int id = selectedPatientId();
        if (id > 0) {
            plan_.treatmentOrder.erase(
                std::remove(plan_.treatmentOrder.begin(), plan_.treatmentOrder.end(), id),
                plan_.treatmentOrder.end());
            if (std::find(plan_.rejectedPatientIds.begin(), plan_.rejectedPatientIds.end(), id) ==
                plan_.rejectedPatientIds.end()) plan_.rejectedPatientIds.push_back(id);
        }
    } else if (contains(x, y, 157, 146, 86, 19)) {
        resolveCurrentTurn();
    } else if (contains(x, y, 250, 146, 62, 19)) {
        returnToMenu();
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
    patientScroll_ = 0;
    gameFinished_ = false;
    notice_ = "NUEVA PARTIDA";
    saveProgress();
    beginCurrentTurn();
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
    if (!preview_) beginCurrentTurn();
    screen_ = Screen::Game;
}

void GraphicalApp::returnToMenu() {
    screen_ = Screen::MainMenu;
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
    patientScroll_ = 0;
    selectedPatientIndex_ = 0;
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
    for (int x = 0; x < static_cast<int>(canvasWidth); x += 16) {
        drawRect(static_cast<float>(x), 28, 1, canvasHeight - 28,
                 sf::Color(12, 29, 46));
    }
    for (int y = 28; y < static_cast<int>(canvasHeight); y += 16) {
        drawRect(0, static_cast<float>(y), canvasWidth, 1,
                 sf::Color(12, 29, 46));
    }
    drawRect(0, 166, canvasWidth, 14, sf::Color(5, 13, 24));
}

void GraphicalApp::drawHeader() {
    drawRect(0, 0, canvasWidth, 28, sf::Color(12, 24, 38));
    drawPixelText("EMERGENCY", 10, 7, red, 2);
    drawPixelText("TYCOON", 121, 7, white, 2);
    drawRect(10, 25, 299, 2, red);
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
    drawButton(129, 49, 165, 18, "NUEVA PARTIDA", true, menuSelection_ == 0);
    drawButton(129, 72, 165, 18, "CONTINUAR", canContinue, menuSelection_ == 1);
    drawButton(129, 95, 165, 18, "CONFIGURACION", true, menuSelection_ == 2);
    drawButton(129, 118, 165, 18, "SALIR", true, menuSelection_ == 3);
    drawPixelText("HOSPITAL DE EMERGENCIAS", 129, 143, pale);
    drawPixelText(settings_.fullscreen ? "PANTALLA COMPLETA" : "MODO VENTANA",
                  129, 154, disabled);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
}

void GraphicalApp::drawSettings() {
    drawPixelText("CONFIGURACION", 82, 40, white, 2);
    drawPixelText("RESOLUCION PIXEL-PERFECT", 80, 58, pale);
    drawButton(88, 75, 24, 18, "<", true, settingsSelection_ == 0);
    drawButton(116, 75, 94, 18,
               std::string(windowLabels[settings_.resolutionIndex]), true,
               settingsSelection_ == 0);
    drawButton(214, 75, 24, 18, ">", true, settingsSelection_ == 0);
    drawButton(94, 102, 152, 18,
               settings_.fullscreen ? "PANTALLA: COMPLETA" : "PANTALLA: VENTANA",
               true, settingsSelection_ == 1);
    drawButton(105, 132, 110, 18, "VOLVER", true, settingsSelection_ == 2);
    drawPixelText("ESCALA ENTERA PARA CONSERVAR PIXELES", 43, 160, pale);
    if (!notice_.empty()) drawPixelText(notice_, 8, 169, pale);
}

void GraphicalApp::drawGame() {
    if (!simulation_) return;
    const int day = preview_ ? preview_->day : simulation_->getDay();
    const int shift = preview_ ? preview_->shift : simulation_->getShift();
    drawPixelText("DIA " + std::to_string(day) + " TURNO " +
                      std::to_string(shift) + "/2",
                  8, 33, white);
    drawPixelText("$" + std::to_string(static_cast<int>(simulation_->getFunds())) +
                      " REP " + std::to_string(simulation_->getReputation()),
                  180, 33, sf::Color(255, 224, 135));
    int doctorLevel = 1;
    for (const core::StaffMember& member : simulation_->getStaff()) {
        if (member.getRole() == core::StaffRole::Doctor) {
            doctorLevel = std::max(doctorLevel, member.getEffectiveLevel());
        }
    }
    drawDoctorSprite(270, 29, doctorLevel);
    drawNurseSprite(292, 29);
    if (lastReport_) {
        drawPixelText("ULTIMO TURNO " +
                          std::to_string(lastReport_->treatedPatientIds.size()) +
                          " ATENDIDOS / " +
                          std::to_string(lastReport_->waitingPatientIds.size()) +
                          " ESPERA",
                      8, 41, sf::Color(125, 225, 160));
    }

    if (gameFinished_) {
        drawRect(21, 55, 278, 72, panel);
        drawPixelText("HOSPITAL CERRADO", 75, 67, red, 2);
        drawPixelText("LA REPUTACION LLEGO A CERO", 63, 91, white);
        drawButton(90, 133, 140, 18, "VOLVER AL MENU", true, true);
        return;
    }
    if (!preview_) return;

    drawPixelText(eventLabel(preview_->event.type), 8, 50,
                  preview_->event.type == simulation::EventType::Routine ? pale : red);
    if (preview_->event.totalAdditionalPatients > 0) {
        drawPixelText("+" + std::to_string(preview_->event.additionalPatients) +
                          "/" + std::to_string(preview_->event.totalAdditionalPatients) +
                          " EXTRA",
                      244, 50, sf::Color(255, 210, 120));
    }

    const auto& patients = preview_->patients;
    const int maxScroll = std::max(0, static_cast<int>(patients.size()) -
                                         visiblePatientRows);
    patientScroll_ = std::clamp(patientScroll_, 0, maxScroll);
    for (int row = 0; row < visiblePatientRows; ++row) {
        const int index = patientScroll_ + row;
        const float y = 59.f + row * 17.f;
        if (index >= static_cast<int>(patients.size())) {
            drawRect(8, y, 304, 15, sf::Color(10, 24, 38));
            continue;
        }
        const simulation::PatientCase& patientCase = patients[index];
        const bool selected = index == selectedPatientIndex_;
        const sf::Color color = triageColor(patientCase.getTriageColor());
        drawRect(8, y, 304, 15, selected ? panelHighlight : panel);
        drawRect(8, y, 3, 15, color);
        drawRect(8, y, 304, 1, selected ? white : sf::Color(38, 61, 78));
        drawPixelText("ID " + std::to_string(patientCase.patient.getid()) + " " +
                          patientCase.patient.getname(),
                      15, y + 4, white);
        drawPixelText("HP " + std::to_string(patientCase.health) + "%",
                      150, y + 4, color);
        drawPixelText(patientCase.insured ? "INS" : "-", 211, y + 4,
                      patientCase.insured ? sf::Color(100, 220, 150) : disabled);
        drawPixelText(std::to_string(simulation::requiredTreatmentEffort(
                          patientCase.patient)) + "U",
                      246, y + 4, pale);
        drawPixelText(core::toString(patientCase.getTriageColor()), 270, y + 4,
                      color);
    }

    if (!plan_.treatmentOrder.empty()) {
        drawPixelText("PRIORIDAD MANUAL ID " +
                          std::to_string(plan_.treatmentOrder.front()),
                      8, 143, sf::Color(255, 224, 135));
    } else if (selectedPatientId() > 0) {
        drawPixelText("SELECCION ID " + std::to_string(selectedPatientId()),
                      8, 143, pale);
    }
    drawButton(7, 156, 82, 18, "T PRIORIDAD", true, false);
    drawButton(94, 156, 61, 18, "R RECHAZA", true, false);
    drawButton(160, 156, 82, 18, "ENTER PASO", true, false);
    drawButton(250, 156, 62, 18, "ESC MENU", true, false);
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

void GraphicalApp::drawButton(float x, float y, float width, float height,
                              const std::string& label, bool enabled,
                              bool selected) {
    const sf::Vector2i mousePixel = sf::Mouse::getPosition(window_);
    const sf::Vector2f mouse = window_.mapPixelToCoords(mousePixel);
    const bool hovered = contains(mouse.x, mouse.y, x, y, width, height);
    const bool highlighted = selected || (enabled && hovered);
    drawRect(x + 2, y + 2, width, height, sf::Color(4, 10, 18));
    drawRect(x, y, width, height,
             highlighted ? panelHighlight : panel);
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

void GraphicalApp::movePatientSelection(int direction) {
    if (!preview_ || preview_->patients.empty()) return;
    selectedPatientIndex_ = std::clamp(
        selectedPatientIndex_ + direction, 0,
        static_cast<int>(preview_->patients.size()) - 1);
    if (selectedPatientIndex_ < patientScroll_) patientScroll_ = selectedPatientIndex_;
    if (selectedPatientIndex_ >= patientScroll_ + visiblePatientRows) {
        patientScroll_ = selectedPatientIndex_ - visiblePatientRows + 1;
    }
}

int GraphicalApp::selectedPatientId() const {
    if (!preview_ || selectedPatientIndex_ < 0 ||
        selectedPatientIndex_ >= static_cast<int>(preview_->patients.size())) {
        return -1;
    }
    return preview_->patients[selectedPatientIndex_].patient.getid();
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
