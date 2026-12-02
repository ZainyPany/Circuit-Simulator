#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "grid_sim/model/CircuitGrid.hpp"
#include "grid_sim/model/TruthTable.hpp"
#include "grid_sim/ui/GridRenderer.hpp"
#include "grid_sim/ui/PowerSupplyPanel.hpp"
#include "grid_sim/ui/SideMenu.hpp"

// Thin application controller coordinating Model (CircuitGrid, TruthTableGenerator) and UI panels.
class SimulatorApp {
private:
    static const unsigned int WIN_WIDTH = 1280;
    static const unsigned int WIN_HEIGHT = 760;

    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;

    CircuitGrid grid;
    SideMenu sideMenu;
    PowerSupplyPanel supplyPanel;
    GridRenderer gridRenderer;

    sf::FloatRect clearAllBtn;
    sf::FloatRect statusPanelBounds;
    sf::FloatRect truthTableBounds;
    sf::FloatRect generateTableBtn;

    // Selection, click-to-wire & explicit pin-level truth table state
    Component* selectedComponent;
    Pin* selectedNodePin;
    Wire* selectedWire;
    Wire* hoveredWire;
    Pin* wiringStartPin;
    Pin* hoveredPin;
    TruthTableData truthTable;
    std::string feedbackMessage;
    bool feedbackIsError;

    bool loadSystemFont();
    void handleLeftClick(sf::Vector2f pos);
    void handlePinClick(Pin* pin);
    void handleGenerateTruthTable();
    void handleBackspaceDelete();

    void drawTopBar();
    void drawStatusAndWarnings();
    void drawTruthTablePanel();

public:
    SimulatorApp();
    int run();
};
