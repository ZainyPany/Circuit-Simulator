#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "grid_sim/model/CircuitGrid.hpp"
#include "grid_sim/ui/PowerSupplyPanel.hpp"

// Describes a pin's screen location and which routing corridor it steps into.
struct PinPort {
    sf::Vector2f pinPos;
    bool entersVerticalCorridor; // true = left/right pin -> vertical gap; false = top/bottom DIP pin -> horizontal gap
    int corridorIndex;           // 0..5 (0 = outer left/top, 1..4 = interior gaps, 5 = outer right/bottom)
};

// Renders the centered 5x5 component grid with routing gaps between cells,
// routes wires neatly through those gaps, and supports pin/cell/wire hit-testing.
class GridRenderer {
private:
    sf::FloatRect canvasBounds;
    sf::Vector2f origin;
    float cellWidth;
    float cellHeight;
    float gapX;
    float gapY;

    float verticalCorridorX(int index) const;
    float horizontalCorridorY(int index) const;
    int closestHorizontalCorridor(float y) const;
    int closestVerticalCorridor(float x) const;

    bool resolvePinPort(const Pin* pin, const CircuitGrid& grid,
                        const PowerSupplyPanel& supplyPanel, PinPort& outPort) const;

    void drawComponent(sf::RenderWindow& window, const sf::Font& font,
                       const Component& comp, bool isSelected,
                       const Pin* wiringStartPin, const Pin* selectedNodePin) const;
    void drawPinDot(sf::RenderWindow& window, sf::Vector2f pos,
                    const Pin* pin, bool isWiringStart, bool isNodeSelected, float radius) const;
    void drawPolyline(sf::RenderWindow& window, const std::vector<sf::Vector2f>& pts,
                      float thickness, sf::Color color) const;

public:
    GridRenderer(sf::FloatRect canvasArea, float cellW, float cellH, float gapWidth, float gapHeight);

    sf::FloatRect cellRect(int row, int col) const;
    sf::Vector2f pinScreenPosition(const Component& comp, std::size_t pinIndex) const;

    // Computes orthogonal polyline routed cleanly through cell gaps (never crossing cells)
    std::vector<sf::Vector2f> computeWirePath(const Wire* wire, std::size_t wireIndex,
                                              const CircuitGrid& grid,
                                              const PowerSupplyPanel& supplyPanel) const;

    // Hit-testing helpers
    bool cellAt(sf::Vector2f mousePos, int& outRow, int& outCol) const;
    Pin* pinAt(sf::Vector2f mousePos, const CircuitGrid& grid) const;
    Wire* wireAt(sf::Vector2f mousePos, const CircuitGrid& grid,
                 const PowerSupplyPanel& supplyPanel) const;

    void draw(sf::RenderWindow& window, const sf::Font& font,
              const CircuitGrid& grid, const PowerSupplyPanel& supplyPanel,
              const Component* selectedComp, const Wire* selectedWire,
              const Wire* hoveredWire, const Pin* wiringStartPin,
              const Pin* selectedNodePin) const;
};
