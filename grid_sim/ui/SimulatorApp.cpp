#include "grid_sim/ui/SimulatorApp.hpp"
#include <iostream>
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/IODevices.hpp"
#include "grid_sim/model/LogicGate.hpp"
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
      generateTableBtn({1024.0f, 543.0f}, {236.0f, 24.0f}),
      selectedComponent(nullptr),
      selectedNodePin(nullptr),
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
    truthTable.statusNote = "1) Click a Pin (or LED/Gate/Probe)\n2) Click 'Generate Truth Table'";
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

// Explicitly generates the Truth Table for ONLY `selectedNodePin` when the user clicks "Generate Truth Table".
void SimulatorApp::handleGenerateTruthTable() {
    wiringStartPin = nullptr;
    if (selectedNodePin == nullptr) {
        truthTable = TruthTableData();
        truthTable.statusNote = "No node selected! Click a Pin (or LED/Gate/Probe) first.";
        feedbackMessage = "Select a specific node pin first, then click Generate Truth Table.";
        feedbackIsError = true;
        return;
    }

    truthTable = TruthTableGenerator::generateForPin(grid, selectedNodePin);
    feedbackMessage = "Generated Truth Table for " + TruthTableGenerator::describePinNode(selectedNodePin);
    feedbackIsError = false;
}

// Two-click wiring controller + explicit node selector:
//   - Clicking any grid component pin also selects that exact pin as `selectedNodePin` for Truth Table generation.
//   - Clicking a second pin wires them; clicking 'Generate Truth Table' cancels pending wire and generates the table.
void SimulatorApp::handlePinClick(Pin* pin) {
    selectedComponent = nullptr;
    selectedWire = nullptr;

    // Remember clicked grid component pins as the selected Truth Table node
    if (pin != nullptr && pin->getOwner() != nullptr) {
        selectedNodePin = pin;
    }

    if (wiringStartPin == nullptr) {
        wiringStartPin = pin;
        feedbackMessage = "Selected node " + TruthTableGenerator::describePinNode(pin) +
                          ". Click 2nd pin to wire or click Generate Truth Table.";
        feedbackIsError = false;
        return;
    }

    std::string err;
    Wire* created = grid.addWire(wiringStartPin, pin, err);
    if (created != nullptr) {
        feedbackMessage = "Connected: " + TruthTableGenerator::describePinNode(created->getSource()) +
                          " -> " + TruthTableGenerator::describePinNode(created->getDestination());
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
        TruthTableGenerator::updateActiveRow(grid, truthTable);
        feedbackMessage = "Deleted selected wire.";
        feedbackIsError = false;
        return;
    }

    if (selectedComponent != nullptr) {
        if (wiringStartPin != nullptr && wiringStartPin->getOwner() == selectedComponent) {
            wiringStartPin = nullptr;
        }
        if (selectedNodePin != nullptr && selectedNodePin->getOwner() == selectedComponent) {
            selectedNodePin = nullptr;
            truthTable = TruthTableData();
            truthTable.statusNote = "Selected node was deleted. Click another pin + Generate.";
        }
        hoveredWire = nullptr;
        std::string tag = "[" + selectedComponent->getCellId() + "] " + selectedComponent->getLabel();
        grid.removeComponent(selectedComponent);
        selectedComponent = nullptr;
        TruthTableGenerator::updateActiveRow(grid, truthTable);
        feedbackMessage = "Deleted " + tag + " and its attached wires.";
        feedbackIsError = false;
    }
}

// Central mouse left-click router checked in priority order:
//   1) Clear All  2) Generate Truth Table  3) SideMenu  4) PowerSupply pins  5) PowerSupply controls
//   6) Grid pins  7) Wires in corridor gaps  8) Grid cells (place or select/toggle).
void SimulatorApp::handleLeftClick(sf::Vector2f pos) {
    // 1. Top bar Clear All button
    if (clearAllBtn.contains(pos)) {
        grid.clearAll();
        selectedComponent = nullptr;
        selectedNodePin = nullptr;
        selectedWire = nullptr;
        hoveredWire = nullptr;
        wiringStartPin = nullptr;
        hoveredPin = nullptr;
        truthTable = TruthTableData();
        truthTable.statusNote = "1) Click a Pin (or LED/Gate/Probe)\n2) Click 'Generate Truth Table'";
        feedbackMessage = "Cleared all components and wires.";
        feedbackIsError = false;
        return;
    }

    // 2. Explicit "Generate Truth Table" button in bottom-right panel
    if (generateTableBtn.contains(pos)) {
        handleGenerateTruthTable();
        return;
    }

    // 3. Left Side Menu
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

    // 4. Power Supply terminal pins (click-to-wire)
    if (Pin* pPin = supplyPanel.findPinAt(pos, grid.getPowerSupply())) {
        handlePinClick(pPin);
        return;
    }

    // 5. Power Supply voltage/toggle controls
    if (supplyPanel.handleClick(pos, grid.getPowerSupply())) {
        grid.simulate();
        TruthTableGenerator::updateActiveRow(grid, truthTable);
        feedbackMessage = "Updated bench power supply.";
        feedbackIsError = false;
        return;
    }

    // 6. Grid component pins (click-to-wire OR select exact node for Truth Table)
    if (Pin* gPin = gridRenderer.pinAt(pos, grid)) {
        handlePinClick(gPin);
        return;
    }

    // 7. Click on any routed wire in the corridor gaps -> select wire for Backspace deletion
    int row = -1, col = -1;
    bool insideCell = gridRenderer.cellAt(pos, row, col);
    if (!insideCell) {
        if (Wire* w = gridRenderer.wireAt(pos, grid, supplyPanel)) {
            wiringStartPin = nullptr;
            selectedWire = w;
            selectedComponent = nullptr;
            feedbackMessage = "Selected wire (" + TruthTableGenerator::describePinNode(w->getSource()) +
                              " -> " + TruthTableGenerator::describePinNode(w->getDestination()) +
                              "). Press Backspace to delete.";
            feedbackIsError = false;
            return;
        }
    }

    // 8. Grid cells (place component, or select/toggle existing component)
    if (insideCell) {
        wiringStartPin = nullptr;
        Component* existing = grid.getComponentAt(row, col);

        if (existing != nullptr) {
            selectedComponent = existing;
            selectedWire = nullptr;
            existing->onClick();
            grid.simulate();
            TruthTableGenerator::updateActiveRow(grid, truthTable);

            std::string cellTag = "[" + existing->getCellId() + "] " + existing->getLabel();

            // Select primary node pin automatically for single-node components (LED, Probe, single LogicGate),
            // while multi-gate DIP ICs require clicking a specific pin so only that node's truth table is generated.
            if (LED* led = dynamic_cast<LED*>(existing)) {
                selectedNodePin = led->getInputPin();
                feedbackMessage = "Selected " + cellTag + ". Click 'Generate Truth Table' or Backspace to delete.";
            } else if (LogicProbe* probe = dynamic_cast<LogicProbe*>(existing)) {
                selectedNodePin = probe->getInputPin();
                feedbackMessage = "Selected " + cellTag + ". Click 'Generate Truth Table' or Backspace to delete.";
            } else if (LogicGate* gate = dynamic_cast<LogicGate*>(existing)) {
                selectedNodePin = gate->getOutputPin();
                feedbackMessage = "Selected " + cellTag + " Out Y. Click 'Generate Truth Table' or Backspace.";
            } else if (dynamic_cast<DipIC*>(existing) != nullptr) {
                feedbackMessage = "Selected " + cellTag + ". Click a specific pin (e.g., Pin 3) + Generate Truth Table.";
            } else {
                feedbackMessage = "Toggled " + cellTag + ". Press Backspace to delete.";
            }
            feedbackIsError = false;
            return;
        }

        if (sideMenu.hasSelectedComponent()) {
            Component* placed = grid.placeComponent(sideMenu.getSelectedKind(), row, col);
            if (placed != nullptr) {
                selectedComponent = placed;
                selectedWire = nullptr;
                feedbackMessage = "Placed " + placed->getLabel() + " in cell [" + placed->getCellId() + "].";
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
    drawLeftText(window, font, "5x5 Grid (A1-E5)  |  Click Pin-to-Pin to Wire  |  Select Node + Generate Truth Table  |  Backspace: Delete",
                 12, sf::Color(155, 168, 195), 365.0f, 27.0f);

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
        std::size_t nl = text.find('\n', start);
        if (nl != std::string::npos && nl - start <= maxChars) {
            lines.push_back(text.substr(start, nl - start));
            start = nl + 1;
            continue;
        }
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
        std::vector<std::string> pLines = wrapText("Probe: " + TruthTableGenerator::describePinNode(hoveredPin) +
                                                   " (" + dir + ") " + stateStr, 33);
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

// Renders the bottom-right Truth Table section: shows the currently selected Pin node,
// the explicit "Generate Truth Table" button, and ONLY that single node's truth table
// (with leaf inputs labeled by their unique Cell IDs A1..E5 and live row highlighted).
void SimulatorApp::drawTruthTablePanel() {
    drawBox(window, truthTableBounds, sf::Color(24, 28, 38), sf::Color(55, 62, 82), 1.5f);

    sf::FloatRect header(truthTableBounds.position, {truthTableBounds.size.x, 24.0f});
    drawBox(window, header, sf::Color(32, 38, 52), sf::Color(55, 62, 82), 1.0f);
    drawCenteredText(window, font, "TRUTH TABLE (NODE)", 11, sf::Color(235, 240, 250),
                     header.position.x + header.size.x * 0.5f,
                     header.position.y + header.size.y * 0.5f);

    float x = truthTableBounds.position.x + 10.0f;

    // Show which specific pin node is currently selected
    std::string nodeDesc = (selectedNodePin != nullptr)
                           ? TruthTableGenerator::describePinNode(selectedNodePin)
                           : "None (click any pin)";
    if (nodeDesc.size() > 30) nodeDesc = nodeDesc.substr(0, 29) + "..";
    drawLeftText(window, font, "Node: " + nodeDesc, 10,
                 selectedNodePin ? sf::Color(115, 220, 255) : sf::Color(145, 155, 175),
                 x, truthTableBounds.position.y + 34.0f);

    // Explicit "Generate Truth Table" button
    sf::Color btnFill = (selectedNodePin != nullptr) ? sf::Color(42, 110, 165) : sf::Color(48, 54, 70);
    sf::Color btnOut  = (selectedNodePin != nullptr) ? sf::Color(115, 200, 255) : sf::Color(85, 92, 112);
    drawBox(window, generateTableBtn, btnFill, btnOut, 1.5f);
    drawCenteredText(window, font, "Generate Truth Table", 11, sf::Color::White,
                     generateTableBtn.position.x + generateTableBtn.size.x * 0.5f,
                     generateTableBtn.position.y + generateTableBtn.size.y * 0.5f);

    float y = generateTableBtn.position.y + generateTableBtn.size.y + 12.0f;

    if (!truthTable.hasTable()) {
        std::vector<std::string> lines = wrapText(truthTable.statusNote, 32);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            drawLeftText(window, font, lines[i], 10, sf::Color(150, 162, 185), x, y);
            y += 15.0f;
        }
        return;
    }

    // Show which node the currently displayed table belongs to
    std::string shownTitle = truthTable.targetTitle;
    if (shownTitle.size() > 32) shownTitle = shownTitle.substr(0, 31) + "..";
    drawLeftText(window, font, "For: " + shownTitle, 10, sf::Color(175, 190, 215), x, y);
    y += 15.0f;

    // Column headers using unique Cell IDs (e.g. A1, B1 | OUT)
    std::size_t n = truthTable.inputLabels.size();
    float tableW = truthTableBounds.size.x - 20.0f;
    float colStep = tableW / static_cast<float>(n + 1);

    for (std::size_t c = 0; c < n; ++c) {
        drawCenteredText(window, font, truthTable.inputLabels[c], 10, sf::Color(140, 195, 245),
                         x + (c + 0.5f) * colStep, y);
    }
    drawCenteredText(window, font, "OUT", 10, sf::Color(250, 210, 90),
                     x + (n + 0.5f) * colStep, y);

    drawThickLine(window, {x, y + 8.0f}, {x + tableW, y + 8.0f}, 1.5f, sf::Color(65, 74, 96));

    // Scale row spacing automatically so 2, 4, 8, or 16 rows all fit cleanly inside panel
    std::size_t rowCount = truthTable.rows.size();
    float rowY = y + 12.0f;
    float availableH = (truthTableBounds.position.y + truthTableBounds.size.y - 6.0f) - rowY;
    float rowH = availableH / static_cast<float>(rowCount);
    if (rowH > 20.0f) rowH = 20.0f;
    unsigned int fontSize = (rowCount > 8) ? 9u : 11u;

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
            TruthTableGenerator::updateActiveRow(grid, truthTable);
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
                          selectedComponent, selectedWire, hoveredWire,
                          wiringStartPin, selectedNodePin);
        supplyPanel.draw(window, font, grid.getPowerSupply(), wiringStartPin);
        drawStatusAndWarnings();
        drawTruthTablePanel();
        window.display();
    }

    return 0;
}
