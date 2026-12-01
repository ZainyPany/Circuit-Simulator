#include "grid_sim/ui/SimulatorApp.hpp"
#include <iostream>
#include "grid_sim/ui/DrawHelpers.hpp"

// Initializes the 1280x730 SFML 3.0 window, loads system font, and positions the SideMenu,
// 5x5 spaced GridRenderer, top-right PowerSupplyPanel, and bottom-right Status/Warnings panel.
SimulatorApp::SimulatorApp()
    : fontLoaded(false),
      sideMenu(10.0f, 62.0f, 212.0f, 656.0f),
      supplyPanel(1014.0f, 62.0f, 256.0f, 292.0f),
      gridRenderer(sf::FloatRect({234.0f, 62.0f}, {768.0f, 656.0f}), 122.0f, 104.0f, 24.0f, 24.0f),
      clearAllBtn({1142.0f, 11.0f}, {126.0f, 30.0f}),
      statusPanelBounds({1014.0f, 366.0f}, {256.0f, 352.0f}),
      selectedComponent(nullptr),
      selectedWire(nullptr),
      hoveredWire(nullptr),
      wiringStartPin(nullptr),
      hoveredPin(nullptr),
      feedbackMessage("Select a component from the left menu, then click a grid cell."),
      feedbackIsError(false) {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;
    window.create(sf::VideoMode({WIN_WIDTH, WIN_HEIGHT}),
                  "Digital Logic Circuit Simulator - 5x5 Grid Edition",
                  sf::Style::Default, sf::State::Windowed, settings);
    window.setFramerateLimit(60);

    fontLoaded = loadSystemFont();
}

// Tries common Windows and Linux/WSL TrueType font paths so the UI renders reliably across OSes.
bool SimulatorApp::loadSystemFont() {
    const char* paths[] = {
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/consola.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf"
    };
    for (int i = 0; i < 5; ++i) {
        if (font.openFromFile(paths[i])) return true;
    }
    return false;
}

// Two-click wiring controller (no drag logic): first click remembers `wiringStartPin`,
// second click asks CircuitGrid::addWire() to validate guardrails and connect them.
void SimulatorApp::handlePinClick(Pin* pin) {
    selectedComponent = nullptr;
    selectedWire = nullptr;

    if (wiringStartPin == nullptr) {
        wiringStartPin = pin;
        feedbackMessage = "Wire start: " + pin->getLabel() + ". Click second pin.";
        feedbackIsError = false;
        return;
    }

    std::string err;
    Wire* created = grid.addWire(wiringStartPin, pin, err);
    if (created != nullptr) {
        feedbackMessage = "Connected: " + created->getSource()->getLabel() +
                          " -> " + created->getDestination()->getLabel();
        feedbackIsError = false;
    } else {
        feedbackMessage = err;
        feedbackIsError = true;
    }
    wiringStartPin = nullptr;
}

// Deletes whichever Wire or Component is currently selected when the user presses Backspace/Delete.
void SimulatorApp::handleBackspaceDelete() {
    if (selectedWire != nullptr) {
        if (hoveredWire == selectedWire) hoveredWire = nullptr;
        grid.removeWire(selectedWire);
        selectedWire = nullptr;
        feedbackMessage = "Deleted selected wire.";
        feedbackIsError = false;
        return;
    }

    if (selectedComponent != nullptr) {
        if (wiringStartPin != nullptr && wiringStartPin->getOwner() == selectedComponent) {
            wiringStartPin = nullptr;
        }
        hoveredWire = nullptr;
        std::string name = selectedComponent->getLabel();
        grid.removeComponent(selectedComponent);
        selectedComponent = nullptr;
        feedbackMessage = "Deleted " + name + " and its attached wires.";
        feedbackIsError = false;
    }
}

// Central mouse left-click router checked in priority order:
//   1) Clear All  2) SideMenu  3) PowerSupply pins  4) PowerSupply controls
//   5) Grid pins  6) Wires in corridor gaps  7) Grid cells (place or select/toggle).
void SimulatorApp::handleLeftClick(sf::Vector2f pos) {
    // 1. Top bar Clear All button
    if (clearAllBtn.contains(pos)) {
        grid.clearAll();
        selectedComponent = nullptr;
        selectedWire = nullptr;
        hoveredWire = nullptr;
        wiringStartPin = nullptr;
        hoveredPin = nullptr;
        feedbackMessage = "Cleared all components and wires.";
        feedbackIsError = false;
        return;
    }

    // 2. Left Side Menu
    if (sideMenu.handleClick(pos)) {
        wiringStartPin = nullptr;
        if (sideMenu.hasSelectedComponent()) {
            feedbackMessage = "Click any empty grid cell to place " +
                              ComponentFactory::displayName(sideMenu.getSelectedKind()) + ".";
        } else {
            feedbackMessage = "Select / Wire mode: click pins to wire, or click item + Backspace to delete.";
        }
        feedbackIsError = false;
        return;
    }

    // 3. Power Supply terminal pins (click-to-wire)
    if (Pin* pPin = supplyPanel.findPinAt(pos, grid.getPowerSupply())) {
        handlePinClick(pPin);
        return;
    }

    // 4. Power Supply voltage/toggle controls
    if (supplyPanel.handleClick(pos, grid.getPowerSupply())) {
        grid.simulate();
        feedbackMessage = "Updated bench power supply.";
        feedbackIsError = false;
        return;
    }

    // 5. Grid component pins (click-to-wire)
    if (Pin* gPin = gridRenderer.pinAt(pos, grid)) {
        handlePinClick(gPin);
        return;
    }

    // 6. Click on any routed wire in the corridor gaps -> select wire for Backspace deletion
    int row = -1, col = -1;
    bool insideCell = gridRenderer.cellAt(pos, row, col);
    if (!insideCell) {
        if (Wire* w = gridRenderer.wireAt(pos, grid, supplyPanel)) {
            wiringStartPin = nullptr;
            selectedWire = w;
            selectedComponent = nullptr;
            feedbackMessage = "Selected wire (" + w->getSource()->getLabel() +
                              " -> " + w->getDestination()->getLabel() +
                              "). Press Backspace to delete.";
            feedbackIsError = false;
            return;
        }
    }

    // 7. Grid cells (place component, or select/toggle existing component)
    if (insideCell) {
        wiringStartPin = nullptr;
        Component* existing = grid.getComponentAt(row, col);

        if (existing != nullptr) {
            selectedComponent = existing;
            selectedWire = nullptr;
            existing->onClick();
            grid.simulate();
            feedbackMessage = "Selected " + existing->getLabel() +
                              " at (" + std::to_string(row + 1) + "," + std::to_string(col + 1) +
                              "). Press Backspace to delete.";
            feedbackIsError = false;
            return;
        }

        if (sideMenu.hasSelectedComponent()) {
            Component* placed = grid.placeComponent(sideMenu.getSelectedKind(), row, col);
            if (placed != nullptr) {
                selectedComponent = placed;
                selectedWire = nullptr;
                feedbackMessage = "Placed " + placed->getLabel() +
                                  " at (" + std::to_string(row + 1) + "," + std::to_string(col + 1) + ").";
                feedbackIsError = false;
            }
            return;
        }

        selectedComponent = nullptr;
        selectedWire = nullptr;
        return;
    }

    wiringStartPin = nullptr;
    selectedComponent = nullptr;
    selectedWire = nullptr;
}

// Renders the top header bar containing the project title, control hint, and Clear All button.
void SimulatorApp::drawTopBar() {
    sf::FloatRect bar({0.0f, 0.0f}, {static_cast<float>(WIN_WIDTH), 52.0f});
    drawBox(window, bar, sf::Color(20, 24, 34), sf::Color(46, 52, 68), 1.5f);

    drawLeftText(window, font, "DIGITAL LOGIC CIRCUIT SIMULATOR", 18,
                 sf::Color(238, 242, 250), 18.0f, 26.0f);
    drawLeftText(window, font, "5x5 Grid  |  Click Pin-to-Pin to Wire  |  Click Component or Wire + Backspace to Delete",
                 12, sf::Color(155, 168, 195), 390.0f, 27.0f);

    drawBox(window, clearAllBtn, sf::Color(140, 48, 48), sf::Color(215, 130, 130), 1.5f);
    drawCenteredText(window, font, "Clear All", 12, sf::Color::White,
                     clearAllBtn.position.x + clearAllBtn.size.x * 0.5f,
                     clearAllBtn.position.y + clearAllBtn.size.y * 0.5f);
}

// Helper: splits long status/warning strings into lines of at most `maxChars` so text fits inside the right panel.
static std::vector<std::string> wrapText(const std::string& text, std::size_t maxChars) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    while (start < text.size()) {
        if (text.size() - start <= maxChars) {
            lines.push_back(text.substr(start));
            break;
        }
        std::size_t split = text.rfind(' ', start + maxChars);
        if (split == std::string::npos || split <= start) {
            split = start + maxChars;
        }
        lines.push_back(text.substr(start, split - start));
        start = split;
        while (start < text.size() && text[start] == ' ') ++start;
    }
    return lines;
}

// Renders the bottom-right panel showing: 1) Live Pin Probe, 2) Action/Guardrail feedback,
// and 3) Active Overvoltage Burnout / Under-Voltage electrical warnings.
void SimulatorApp::drawStatusAndWarnings() {
    drawBox(window, statusPanelBounds, sf::Color(24, 28, 38), sf::Color(55, 62, 82), 1.5f);

    sf::FloatRect header(statusPanelBounds.position, {statusPanelBounds.size.x, 30.0f});
    drawBox(window, header, sf::Color(32, 38, 52), sf::Color(55, 62, 82), 1.0f);
    drawCenteredText(window, font, "STATUS & WARNINGS", 12, sf::Color(235, 240, 250),
                     header.position.x + header.size.x * 0.5f,
                     header.position.y + header.size.y * 0.5f);

    float x = statusPanelBounds.position.x + 12.0f;
    float y = statusPanelBounds.position.y + 44.0f;

    // 1. Live Pin Probe
    drawLeftText(window, font, "PIN PROBE:", 11, sf::Color(135, 175, 225), x, y);
    y += 18.0f;
    if (hoveredPin != nullptr) {
        std::string dir = (hoveredPin->getDirection() == Pin::Direction::Output) ? "OUT" : "IN";
        std::string stateStr = hoveredPin->getRole() == Pin::Role::Gnd
            ? (hoveredPin->isConnectedToGnd() ? "GND (0.0V)" : "OPEN")
            : (formatVoltage(hoveredPin->getVoltage()) + (hoveredPin->isHigh() ? " [HIGH]" : " [LOW]"));
        std::vector<std::string> pLines = wrapText(hoveredPin->getLabel() + " (" + dir + "): " + stateStr, 31);
        for (std::size_t i = 0; i < pLines.size() && i < 3; ++i) {
            drawLeftText(window, font, pLines[i], 11, sf::Color(225, 232, 245), x, y);
            y += 16.0f;
        }
    } else {
        drawLeftText(window, font, "Hover any pin to inspect voltage.", 11, sf::Color(140, 150, 170), x, y);
        y += 18.0f;
    }

    y += 8.0f;
    // 2. Last action / Guardrail feedback
    drawLeftText(window, font, "ACTION / GUARDRAIL:", 11, sf::Color(135, 175, 225), x, y);
    y += 18.0f;
    sf::Color msgCol = feedbackIsError ? sf::Color(255, 110, 110) : sf::Color(200, 215, 235);
    std::vector<std::string> mLines = wrapText(feedbackMessage, 31);
    for (std::size_t i = 0; i < mLines.size() && i < 4; ++i) {
        drawLeftText(window, font, mLines[i], 11, msgCol, x, y);
        y += 16.0f;
    }

    y += 10.0f;
    // 3. Active Electrical Warnings (Overvoltage Burnout / Under-voltage)
    const std::vector<std::string>& warns = grid.getWarnings();
    sf::Color warnTitleCol = warns.empty() ? sf::Color(90, 210, 130) : sf::Color(255, 95, 95);
    drawLeftText(window, font,
                 warns.empty() ? "HEALTH: ALL OK" : ("WARNINGS (" + std::to_string(warns.size()) + "):"),
                 11, warnTitleCol, x, y);
    y += 18.0f;

    if (warns.empty()) {
        drawLeftText(window, font, "TTL Safe: 2.0V-5.5V HIGH, <=0.8V LOW", 10, sf::Color(145, 160, 180), x, y);
        y += 16.0f;
        drawLeftText(window, font, ">5.5V triggers Overvoltage Burnout!", 10, sf::Color(145, 160, 180), x, y);
    } else {
        float maxY = statusPanelBounds.position.y + statusPanelBounds.size.y - 12.0f;
        for (std::size_t w = 0; w < warns.size() && y < maxY; ++w) {
            bool isBurn = (warns[w].find("BURNOUT") != std::string::npos ||
                           warns[w].find("OVERVOLTAGE") != std::string::npos);
            sf::Color wCol = isBurn ? sf::Color(255, 95, 95) : sf::Color(250, 195, 70);
            std::vector<std::string> wLines = wrapText("! " + warns[w], 31);
            for (std::size_t i = 0; i < wLines.size() && y < maxY; ++i) {
                drawLeftText(window, font, wLines[i], 11, wCol, x, y);
                y += 15.0f;
            }
            y += 4.0f;
        }
    }
}

// Main 60 FPS application loop: polls mouse/keyboard events, dispatches interactions, and renders all panels.
int SimulatorApp::run() {
    if (!fontLoaded) {
        std::cerr << "Error: Could not load a system font.\n";
        return 1;
    }

    while (window.isOpen()) {
        while (auto event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (auto moved = event->getIf<sf::Event::MouseMoved>()) {
                sf::Vector2f pos = window.mapPixelToCoords(moved->position);
                hoveredPin = supplyPanel.findPinAt(pos, grid.getPowerSupply());
                if (hoveredPin == nullptr) {
                    hoveredPin = gridRenderer.pinAt(pos, grid);
                }
                hoveredWire = (hoveredPin == nullptr) ? gridRenderer.wireAt(pos, grid, supplyPanel) : nullptr;
            } else if (auto key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Backspace ||
                    key->code == sf::Keyboard::Key::Delete) {
                    handleBackspaceDelete();
                } else if (key->code == sf::Keyboard::Key::Escape) {
                    wiringStartPin = nullptr;
                    selectedComponent = nullptr;
                    selectedWire = nullptr;
                    sideMenu.clearSelection();
                    feedbackMessage = "Cancelled selection.";
                    feedbackIsError = false;
                }
            } else if (auto click = event->getIf<sf::Event::MouseButtonPressed>()) {
                sf::Vector2f pos = window.mapPixelToCoords(click->position);
                if (click->button == sf::Mouse::Button::Right) {
                    wiringStartPin = nullptr;
                    sideMenu.clearSelection();
                    feedbackMessage = "Exited placement / wire mode.";
                    feedbackIsError = false;
                } else if (click->button == sf::Mouse::Button::Left) {
                    handleLeftClick(pos);
                }
            }
        }

        window.clear(sf::Color(18, 21, 30));
        drawTopBar();
        sideMenu.draw(window, font);
        gridRenderer.draw(window, font, grid, supplyPanel,
                          selectedComponent, selectedWire, hoveredWire, wiringStartPin);
        supplyPanel.draw(window, font, grid.getPowerSupply(), wiringStartPin);
        drawStatusAndWarnings();
        window.display();
    }

    return 0;
}
