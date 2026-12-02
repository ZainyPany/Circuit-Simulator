#include "grid_sim/model/CircuitGrid.hpp"
#include "grid_sim/model/AdvancedModules.hpp"
#include "grid_sim/model/IODevices.hpp"

// Initializes an empty 5x5 grid with all cells set to nullptr and runs an initial simulation pass.
CircuitGrid::CircuitGrid() : nextWireColorIndex(0) {
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            cells[r][c] = nullptr;
        }
    }
    simulate();
}

// Checks whether (row, col) lies within the 5x5 grid bounds (0..4).
bool CircuitGrid::isValidCell(int row, int col) const {
    return row >= 0 && row < ROWS && col >= 0 && col < COLS;
}

// Returns true if an existing wire already drives `inputPin` (prevents multi-driver short circuits).
bool CircuitGrid::inputAlreadyDriven(const Pin* inputPin) const {
    for (std::size_t i = 0; i < wires.size(); ++i) {
        if (wires[i]->getDestination() == inputPin) {
            return true;
        }
    }
    return false;
}

// Returns the Component occupying cell (row, col), or nullptr if empty or out of bounds.
Component* CircuitGrid::getComponentAt(int row, int col) const {
    if (!isValidCell(row, col)) return nullptr;
    return cells[row][col];
}

// Uses ComponentFactory::create() to place a new component into an empty (row, col) cell and re-simulates.
// Returns nullptr if the cell is already occupied or out of bounds.
Component* CircuitGrid::placeComponent(ComponentKind kind, int row, int col) {
    if (!isValidCell(row, col) || cells[row][col] != nullptr) {
        return nullptr;
    }

    std::unique_ptr<Component> comp = ComponentFactory::create(kind, row, col);
    if (!comp) return nullptr;

    Component* raw = comp.get();
    cells[row][col] = raw;
    components.push_back(std::move(comp));
    simulate();
    return raw;
}

// Deletes a component from the grid and automatically removes every Wire attached to its pins
// so no dangling Pin* pointers ever remain, then re-simulates.
bool CircuitGrid::removeComponent(Component* comp) {
    if (comp == nullptr) return false;

    int r = comp->getRow();
    int c = comp->getCol();
    if (isValidCell(r, c) && cells[r][c] == comp) {
        cells[r][c] = nullptr;
    }

    // Remove every wire connected to any pin of this component
    std::vector<std::unique_ptr<Wire>> keptWires;
    for (std::size_t i = 0; i < wires.size(); ++i) {
        Pin* src = wires[i]->getSource();
        Pin* dst = wires[i]->getDestination();
        if (src->getOwner() != comp && dst->getOwner() != comp) {
            keptWires.push_back(std::move(wires[i]));
        }
    }
    wires = std::move(keptWires);

    // Erase component from owning vector
    for (std::size_t i = 0; i < components.size(); ++i) {
        if (components[i].get() == comp) {
            components.erase(components.begin() + static_cast<std::ptrdiff_t>(i));
            simulate();
            return true;
        }
    }
    return false;
}

// Validates guardrails via Wire::canConnect() + single-driver check, assigns the next cycling color (0..4),
// creates a Wire between pins a and b, and re-simulates. Writes reason into errorOut if blocked.
Wire* CircuitGrid::addWire(Pin* a, Pin* b, std::string& errorOut) {
    if (!Wire::canConnect(a, b, errorOut)) {
        return nullptr;
    }

    Pin* outPin = (a->getDirection() == Pin::Direction::Output) ? a : b;
    Pin* inPin  = (a->getDirection() == Pin::Direction::Output) ? b : a;

    // Prevent two outputs from driving the same input pin
    if (inputAlreadyDriven(inPin)) {
        errorOut = "Blocked: That input pin already has a wire connected.";
        return nullptr;
    }

    int colorIdx = nextWireColorIndex;
    nextWireColorIndex = (nextWireColorIndex + 1) % WIRE_COLOR_COUNT;

    std::unique_ptr<Wire> w(new Wire(outPin, inPin, colorIdx));
    Wire* raw = w.get();
    wires.push_back(std::move(w));
    simulate();
    return raw;
}

// Removes a single selected Wire from the circuit and immediately re-simulates.
bool CircuitGrid::removeWire(Wire* wire) {
    if (wire == nullptr) return false;
    for (std::size_t i = 0; i < wires.size(); ++i) {
        if (wires[i].get() == wire) {
            wires.erase(wires.begin() + static_cast<std::ptrdiff_t>(i));
            simulate();
            return true;
        }
    }
    return false;
}

// Removes all components and wires from the 5x5 grid and resets wire color cycling & warnings.
void CircuitGrid::clearAll() {
    wires.clear();
    components.clear();
    nextWireColorIndex = 0;
    for (int r = 0; r < ROWS; ++r) {
        for (int c = 0; c < COLS; ++c) {
            cells[r][c] = nullptr;
        }
    }
    simulate();
}

// Advances every placed ClockSource by dt seconds; if any clock flipped state, re-simulates and returns true.
bool CircuitGrid::tickClocks(float dt) {
    bool anyToggled = false;
    for (std::size_t i = 0; i < components.size(); ++i) {
        ClockSource* clk = dynamic_cast<ClockSource*>(components[i].get());
        if (clk != nullptr && clk->tick(dt)) {
            anyToggled = true;
        }
    }
    if (anyToggled) {
        simulate();
    }
    return anyToggled;
}

// Core simulation step: updates PowerSupply pins, resets all input pins, runs 12 propagation passes
// of Component::evaluate() + Wire::propagate() so chained gates settle, and collects active warnings.
void CircuitGrid::simulate() {
    powerSupply.updatePins();
    float fixed5V = powerSupply.getFixed5VOutput();

    // 1. Feed board's fixed 5V supply to Switches/PushButtons/Clocks & reset all input pins
    for (std::size_t i = 0; i < components.size(); ++i) {
        Switch* sw = dynamic_cast<Switch*>(components[i].get());
        if (sw != nullptr) {
            sw->setSupplyVoltage(fixed5V);
        }
        for (std::size_t p = 0; p < components[i]->getPinCount(); ++p) {
            Pin* pin = components[i]->getPin(p);
            if (pin->getDirection() == Pin::Direction::Input) {
                pin->resetInput();
            }
        }
    }

    // 2. Iteratively propagate wires and evaluate combinational components
    for (int pass = 0; pass < 12; ++pass) {
        for (std::size_t i = 0; i < components.size(); ++i) {
            components[i]->evaluate();
        }
        for (std::size_t w = 0; w < wires.size(); ++w) {
            wires[w]->propagate();
        }
    }

    // 2b. Latch rising-edge sequential ShiftRegister4 components once per step, then propagate their new Q0..Q3
    bool anyShiftReg = false;
    for (std::size_t i = 0; i < components.size(); ++i) {
        ShiftRegister4* sr = dynamic_cast<ShiftRegister4*>(components[i].get());
        if (sr != nullptr) {
            sr->latchClockEdge();
            anyShiftReg = true;
        }
    }
    if (anyShiftReg) {
        for (int pass = 0; pass < 6; ++pass) {
            for (std::size_t i = 0; i < components.size(); ++i) {
                components[i]->evaluate();
            }
            for (std::size_t w = 0; w < wires.size(); ++w) {
                wires[w]->propagate();
            }
        }
    }

    // Final evaluate pass so component health/LEDs match final propagated voltages
    for (std::size_t i = 0; i < components.size(); ++i) {
        components[i]->evaluate();
    }

    // 3. Collect all active warnings (overvoltage burnout & weak/under-voltage)
    warnings.clear();
    for (std::size_t i = 0; i < components.size(); ++i) {
        if (!components[i]->getWarningMessage().empty()) {
            warnings.push_back(components[i]->getWarningMessage());
        }
    }
}

// Mutable accessor to the 4-channel Bench PowerSupply.
PowerSupply& CircuitGrid::getPowerSupply() { return powerSupply; }

// Read-only accessor to the 4-channel Bench PowerSupply.
const PowerSupply& CircuitGrid::getPowerSupply() const { return powerSupply; }

// Read-only accessor to all placed Components (used by GridRenderer).
const std::vector<std::unique_ptr<Component>>& CircuitGrid::getComponents() const { return components; }

// Read-only accessor to all connected Wires (used by GridRenderer).
const std::vector<std::unique_ptr<Wire>>& CircuitGrid::getWires() const { return wires; }

// Read-only accessor to all active overvoltage/under-voltage warnings (shown in Status panel).
const std::vector<std::string>& CircuitGrid::getWarnings() const { return warnings; }
