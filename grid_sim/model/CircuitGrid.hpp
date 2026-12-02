#pragma once
#include <memory>
#include <string>
#include <vector>
#include "grid_sim/model/Component.hpp"
#include "grid_sim/model/ComponentFactory.hpp"
#include "grid_sim/model/PowerSupply.hpp"
#include "grid_sim/model/Wire.hpp"

// Owns the 5x5 component grid, wires, and 4-channel PowerSupply.
// Pure C++17 simulation model (zero SFML dependencies).
class CircuitGrid {
public:
    static const int ROWS = 5;
    static const int COLS = 5;
    static const int WIRE_COLOR_COUNT = 5;

private:
    Component* cells[ROWS][COLS];
    std::vector<std::unique_ptr<Component>> components;
    std::vector<std::unique_ptr<Wire>> wires;
    PowerSupply powerSupply;
    std::vector<std::string> warnings;
    int nextWireColorIndex;

    bool isValidCell(int row, int col) const;
    bool inputAlreadyDriven(const Pin* inputPin) const;

public:
    CircuitGrid();

    Component* getComponentAt(int row, int col) const;
    Component* placeComponent(ComponentKind kind, int row, int col);
    bool removeComponent(Component* comp);

    Wire* addWire(Pin* a, Pin* b, std::string& errorOut);
    bool removeWire(Wire* wire);
    void clearAll();

    // Advances all placed ClockSource components; re-simulates and returns true if any toggled.
    bool tickClocks(float dt);
    void simulate();

    PowerSupply& getPowerSupply();
    const PowerSupply& getPowerSupply() const;

    const std::vector<std::unique_ptr<Component>>& getComponents() const;
    const std::vector<std::unique_ptr<Wire>>& getWires() const;
    const std::vector<std::string>& getWarnings() const;
};
