#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "grid_sim/model/CircuitGrid.hpp"
#include "grid_sim/ui/GridRenderer.hpp"
#include "grid_sim/ui/PowerSupplyPanel.hpp"
#include "grid_sim/ui/SideMenu.hpp"

// Thin application controller coordinating Model (CircuitGrid) and UI panels.
class SimulatorApp {
private:
    static const unsigned int WIN_WIDTH = 1280;
    static const unsigned int WIN_HEIGHT = 730;

    sf::RenderWindow window;
    sf::Font font;
    bool fontLoaded;

    CircuitGrid grid;
    SideMenu sideMenu;
    PowerSupplyPanel supplyPanel;
    GridRenderer gridRenderer;

    sf::FloatRect clearAllBtn;
    sf::FloatRect statusPanelBounds;

    // Selection & click-to-wire state (no drag logic needed)
    Component* selectedComponent;
    Wire* selectedWire;
    Wire* hoveredWire;
    Pin* wiringStartPin;
    Pin* hoveredPin;
    std::string feedbackMessage;
    bool feedbackIsError;

    bool loadSystemFont();
    void handleLeftClick(sf::Vector2f pos);
    void handlePinClick(Pin* pin);
    void handleBackspaceDelete();

    void drawTopBar();
    void drawStatusAndWarnings();

public:
    SimulatorApp();
    int run();
};
