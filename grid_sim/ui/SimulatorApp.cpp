#include "grid_sim/ui/SimulatorApp.hpp"
#include <iostream>
#include "grid_sim/model/IODevices.hpp"
#include "grid_sim/ui/DrawHelpers.hpp"

// Initializes the 1280x760 SFML 3.0 window, loads system font, and positions the SideMenu,
// 5x5 spaced GridRenderer, top-right PowerSupplyPanel, Status/Warnings panel, and Truth Table panel.
SimulatorApp::SimulatorApp()
    : fontLoaded(false),
      sideMenu(10.0f, 62.0f, 212.0f, 686.0f),
      supplyPanel(1014.0f, 62.0f, 256.0f, 258.0f),
      gridRenderer(sf::FloatRect({234.0f, 62.0f}, {768.0f, 686.0f}), 122.0f, 108.0f, 24.0f, 24.0f),
      clearAllBtn({1142.0f, 11.0f}, {126.0f, 30.0f}),
      statusPanelBounds({1014.0f, 328.0f}, {256.0f, 162.0f}),
      truthTableBounds({1014.0f, 498.0f}, {256.0f, 250.0f}),
      selectedComponent(nullptr),
      truthTableTarget(nullptr),
      selectedWire(nullptr),
      hoveredWire(nullptr),
      wiringStartPin(nullptr),
      hoveredPin(nullptr),
      feedbackMessage("Select a component on the left, then click a grid cell."),
      feedbackIsError(false) {
    sf::ContextSettings settings;
    settings.antiAliasingLevel = 8;
    window.create(sf::VideoMode({WIN_WIDTH, WIN_HEIGHT}),
                  "Digital Logic Circuit Simulator - 5x5 Grid Edition",
                  sf::Style::Default, sf::State::Windowed, settings);
    window.setFramerateLimit(60);

    fontLoaded = loadSystemFont();
    refreshTruthTable();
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

// Recomputes the bottom-right Truth Table for the pinned output/gate component (via backward DFS).
void SimulatorApp::refreshTruthTable() {
    truthTable = TruthTableGenerator::generate(grid, truthTableTarget);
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
        refreshTruthTable();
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
        refreshTruthTable();
        return;
    }

    if (selectedComponent != nullptr) {
        if (wiringStartPin != nullptr && wiringStartPin->getOwner() == selectedComponent) {
            wiringStartPin = nullptr;
        }
        if (truthTableTarget == selectedComponent) {
            truthTableTarget = nullptr;
        }
        hoveredWire = nullptr;
        std::string name = selectedComponent->getLabel();
        grid.removeComponent(selectedComponent);
        selectedComponent = nullptr;
        feedbackMessage = "Deleted " + name + " and its attached wires.";
        feedbackIsError = false;
        refreshTruthTable();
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
        truthTableTarget = nullptr;
        selectedWire = nullptr;
        hoveredWire = nullptr;
        wiringStartPin = nullptr;
        hoveredPin = nullptr;
        feedbackMessage = "Cleared all components and wires.";
        feedbackIsError = false;
        refreshTruthTable();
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
        refreshTruthTable();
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

            // Pin non-input nodes (Gates, DIP ICs, LEDs, Probes) as the active Truth Table target
            // so toggling Buttons/Switches updates the highlighted live row without losing the table!
            if (dynamic_cast<Switch*>(existing) == nullptr) {
                truthTableTarget = existing;
            }
            refreshTruthTable();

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
                if (dynamic_cast<Switch*>(placed) == nullptr) {
                    truthTableTarget = placed;
                }
                refreshTruthTable();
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
    drawLeftText(window, font, "5x5 Grid  |  Click Pin-to-Pin to Wire  |  Click Gate/LED for Truth Table  |  Backspace: Delete",
                 12, sf::Color(155, 168, 195), 375.0f, 27.0f);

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

// Renders the mid-right panel showing: 1) Live Pin Probe, 2) Action/Guardrail feedback,
// and 3) Active Overvoltage Burnout / Under-Voltage electrical warnings.
void SimulatorApp::drawStatusAndWarnings() {
    drawBox(window, statusPanelBounds, sf::Color(24, 28, 38), sf::Color(55, 62, 82), 1.5f);

    sf::FloatRect header(statusPanelBounds.position, {statusPanelBounds.size.x, 26.0f});
    drawBox(window, header, sf::Color(32, 38, 52), sf::Color(55, 62, 82), 1.0f);
    drawCenteredText(window, font, "STATUS & WARNINGS", 11, sf::Color(235, 240, 250),
                     header.position.x + header.size.x * 0.5f,
                     header.position.y + header.size.y * 0.5f);

    float x = statusPanelBounds.position.x + 10.0f;
    float y = statusPanelBounds.position.y + 37.0f;
    float maxY = statusPanelBounds.position.y + statusPanelBounds.size.y - 8.0f;

    // 1. Live Pin Probe
    if (hoveredPin != nullptr) {
        std::string dir = (hoveredPin->getDirection() == Pin::Direction::Output) ? "OUT" : "IN";
        std::string stateStr = hoveredPin->getRole() == Pin::Role::Gnd
            ? (hoveredPin->isConnectedToGnd() ? "GND" : "OPEN")
            : (formatVoltage(hoveredPin->getVoltage()) + (hoveredPin->isHigh() ? " [1]" : " [0]"));
        std::vector<std::string> pLines = wrapText("Probe: " + hoveredPin->getLabel() + " (" + dir + ") " + stateStr, 33);
        for (std::size_t i = 0; i < pLines.size() && i < 2; ++i) {
            drawLeftText(window, font, pLines[i], 10, sf::Color(150, 220, 255), x, y);
            y += 14.0f;
        }
    } else {
        drawLeftText(window, font, "Probe: Hover any pin for voltage", 10, sf::Color(140, 150, 170), x, y);
        y += 15.0f;
    }

    y += 4.0f;
    // 2. Last action / Guardrail feedback
    sf::Color msgCol = feedbackIsError ? sf::Color(255, 110, 110) : sf::Color(200, 215, 235);
    std::vector<std::string> mLines = wrapText(feedbackMessage, 33);
    for (std::size_t i = 0; i < mLines.size() && i < 2; ++i) {
        drawLeftText(window, font, mLines[i], 10, msgCol, x, y);
        y += 14.0f;
    }

    y += 6.0f;
    // 3. Active Electrical Warnings
    const std::vector<std::string>& warns = grid.getWarnings();
    sf::Color warnTitleCol = warns.empty() ? sf::Color(90, 210, 130) : sf::Color(255, 95, 95);
    drawLeftText(window, font,
                 warns.empty() ? "HEALTH: ALL OK (<=5.5V Safe)" : ("WARNINGS (" + std::to_string(warns.size()) + "):"),
                 10, warnTitleCol, x, y);
    y += 15.0f;

    for (std::size_t w = 0; w < warns.size() && y < maxY; ++w) {
        bool isBurn = (warns[w].find("BURNOUT") != std::string::npos ||
                       warns[w].find("OVERVOLTAGE") != std::string::npos);
        sf::Color wCol = isBurn ? sf::Color(255, 95, 95) : sf::Color(250, 195, 70);
        std::vector<std::string> wLines = wrapText("! " + warns[w], 33);
        for (std::size_t i = 0; i < wLines.size() && y < maxY; ++i) {
            drawLeftText(window, font, wLines[i], 10, wCol, x, y);
            y += 13.0f;
        }
        y += 2.0f;
    }
}

// Renders the bottom-right live Truth Table section for the selected Gate/LED/Probe,
// highlighting the currently active input combination row in green.
void SimulatorApp::drawTruthTablePanel() {
    drawBox(window, truthTableBounds, sf::Color(24, 28, 38), sf::Color(55, 62, 82), 1.5f);

    sf::FloatRect header(truthTableBounds.position, {truthTableBounds.size.x, 26.0f});
    drawBox(window, header, sf::Color(32, 38, 52), sf::Color(55, 62, 82), 1.0f);
    std::string title = truthTable.targetTitle.empty()
                        ? "TRUTH TABLE"
                        : ("TRUTH TABLE: " + truthTable.targetTitle);
    drawCenteredText(window, font, title, 11, sf::Color(235, 240, 250),
                     header.position.x + header.size.x * 0.5f,
                     header.position.y + header.size.y * 0.5f);

    float x = truthTableBounds.position.x + 12.0f;
    float y = truthTableBounds.position.y + 38.0f;

    if (!truthTable.hasTable()) {
        std::vector<std::string> lines = wrapText(truthTable.statusNote, 32);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            drawLeftText(window, font, lines[i], 11, sf::Color(150, 162, 185), x, y);
            y += 16.0f;
        }
        return;
    }

    // Build table column X positions
    std::size_t n = truthTable.inputLabels.size();
    float tableW = truthTableBounds.size.x - 24.0f;
    float colStep = tableW / static_cast<float>(n + 1);

    // Column headers (A, B, ... | OUT)
    for (std::size_t c = 0; c < n; ++c) {
        drawCenteredText(window, font, truthTable.inputLabels[c], 11, sf::Color(140, 185, 240),
                         x + (c + 0.5f) * colStep, y);
    }
    drawCenteredText(window, font, "OUT", 11, sf::Color(250, 210, 90),
                     x + (n + 0.5f) * colStep, y);

    // Header divider line
    drawThickLine(window, {x, y + 10.0f}, {x + tableW, y + 10.0f}, 1.5f, sf::Color(65, 74, 96));

    // Scale row spacing automatically so 2, 4, 8, or 16 rows all fit cleanly
    std::size_t rowCount = truthTable.rows.size();
    float availableH = truthTableBounds.position.y + truthTableBounds.size.y - (y + 18.0f);
    float rowH = availableH / static_cast<float>(rowCount);
    if (rowH > 22.0f) rowH = 22.0f;
    unsigned int fontSize = (rowCount > 8) ? 10u : 11u;

    float rowY = y + 14.0f;
    for (std::size_t r = 0; r < rowCount; ++r) {
        bool isActive = (static_cast<int>(r) == truthTable.activeRowIndex);
        if (isActive) {
            sf::FloatRect hl({x - 2.0f, rowY}, {tableW + 4.0f, rowH - 1.0f});
            drawBox(window, hl, sf::Color(40, 105, 68, 175), sf::Color(90, 230, 135), 1.0f);
        }

        float cy = rowY + rowH * 0.5f;
        for (std::size_t c = 0; c < n; ++c) {
            bool bit = truthTable.rows[r][c];
            drawCenteredText(window, font, bit ? "1" : "0", fontSize,
                             isActive ? sf::Color::White : sf::Color(200, 210, 225),
                             x + (c + 0.5f) * colStep, cy);
        }

        bool outBit = truthTable.outputs[r];
        drawCenteredText(window, font, outBit ? "1" : "0", fontSize,
                         outBit ? sf::Color(85, 245, 125) : sf::Color(150, 160, 180),
                         x + (n + 0.5f) * colStep, cy);

        rowY += rowH;
    }
}

// Main 60 FPS application loop: ticks clocks, polls mouse/keyboard events, dispatches interactions, and renders all panels.
int SimulatorApp::run() {
    if (!fontLoaded) {
        std::cerr << "Error: Could not load a system font.\n";
        return 1;
    }

    sf::Clock frameClock;

    while (window.isOpen()) {
        float dt = frameClock.restart().asSeconds();
        if (grid.tickClocks(dt)) {
            refreshTruthTable();
        }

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
        drawTruthTablePanel();
        window.display();
    }

    return 0;
}
