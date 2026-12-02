#include "grid_sim/model/TruthTable.hpp"
#include <algorithm>
#include <set>
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/IODevices.hpp"

// Helper: reads the single boolean value of ONLY `targetPin` after a simulation pass.
static bool readPinOutput(const Pin* targetPin) {
    if (targetPin == nullptr) return false;
    if (const LED* led = dynamic_cast<const LED*>(targetPin->getOwner())) {
        return led->isLit();
    }
    return targetPin->isHigh();
}

// Formats a human-readable identifier for any Pin using its owning component's Cell ID (e.g., "[C2] 7408 AND Pin 3").
std::string TruthTableGenerator::describePinNode(const Pin* pin) {
    if (pin == nullptr) return "None";
    const Component* owner = pin->getOwner();
    if (owner != nullptr) {
        return "[" + owner->getCellId() + "] " + pin->getLabel();
    }
    return pin->getLabel();
}

// Performs pin-level backward DFS starting from `targetPin` ONLY (ignoring unrelated gates on the same DIP IC),
// sweeps all 2^N combinations of discovered leaf Switch/PushButton/Clock inputs, and restores live states.
TruthTableData TruthTableGenerator::generateForPin(CircuitGrid& grid, Pin* targetPin) {
    TruthTableData data;
    if (targetPin == nullptr) {
        data.statusNote = "1) Click a Pin (or LED/Gate/Probe)\n2) Click 'Generate Truth Table'";
        return data;
    }

    data.targetTitle = describePinNode(targetPin);

    // 1. Pin-level backward DFS to find ONLY the leaf inputs feeding `targetPin`
    std::set<const Pin*> visitedPins;
    std::set<Switch*> seenLeaves;
    std::vector<const Pin*> stack;
    std::vector<Switch*> leafInputs;

    visitedPins.insert(targetPin);
    stack.push_back(targetPin);

    const std::vector<std::unique_ptr<Wire>>& wires = grid.getWires();
    while (!stack.empty()) {
        const Pin* curPin = stack.back();
        stack.pop_back();

        if (curPin->getDirection() == Pin::Direction::Input) {
            // Follow incoming wire(s) driving this specific input pin
            for (std::size_t w = 0; w < wires.size(); ++w) {
                if (wires[w]->getDestination() == curPin) {
                    const Pin* src = wires[w]->getSource();
                    if (src != nullptr && visitedPins.find(src) == visitedPins.end()) {
                        visitedPins.insert(src);
                        stack.push_back(src);
                    }
                }
            }
        } else {
            // Output pin: trace back through ONLY the inputs that actually feed this specific output pin
            Component* owner = curPin->getOwner();
            if (owner == nullptr) continue; // PowerSupply pin (constant source, not a toggle leaf)

            if (Switch* sw = dynamic_cast<Switch*>(owner)) {
                if (seenLeaves.find(sw) == seenLeaves.end()) {
                    seenLeaves.insert(sw);
                    leafInputs.push_back(sw);
                }
                continue;
            }

            if (const DipIC* dip = dynamic_cast<const DipIC*>(owner)) {
                // Only push the 1 or 2 input pins of the specific internal gate driving `curPin`!
                std::vector<const Pin*> gateIns = dip->getUpstreamInputPinsFor(curPin);
                for (std::size_t i = 0; i < gateIns.size(); ++i) {
                    if (gateIns[i] != nullptr && visitedPins.find(gateIns[i]) == visitedPins.end()) {
                        visitedPins.insert(gateIns[i]);
                        stack.push_back(gateIns[i]);
                    }
                }
            } else {
                // Single LogicGate (1 gate per component): push all its input pins
                std::vector<Pin*> ins = owner->getInputPins();
                for (std::size_t i = 0; i < ins.size(); ++i) {
                    if (ins[i] != nullptr && visitedPins.find(ins[i]) == visitedPins.end()) {
                        visitedPins.insert(ins[i]);
                        stack.push_back(ins[i]);
                    }
                }
            }
        }
    }

    if (leafInputs.empty()) {
        data.statusNote = "No Button/Switch/Clock inputs feed " + data.targetTitle + ".";
        return data;
    }
    if (leafInputs.size() > MAX_INPUTS) {
        data.statusNote = "Found " + std::to_string(leafInputs.size()) +
                          " inputs feeding this node (max 4 supported).";
        return data;
    }

    // 2. Sort leaf inputs by Cell ID order (A1..E5) so table columns are clean and predictable
    std::sort(leafInputs.begin(), leafInputs.end(), [](const Switch* a, const Switch* b) {
        if (a->getRow() != b->getRow()) return a->getRow() < b->getRow();
        return a->getCol() < b->getCol();
    });

    const std::size_t n = leafInputs.size();
    std::vector<bool> savedStates(n, false);

    for (std::size_t i = 0; i < n; ++i) {
        data.inputLabels.push_back(leafInputs[i]->getCellId()); // Unique Cell ID header (e.g. "A1", "B1")
        data.inputCells.push_back({leafInputs[i]->getRow(), leafInputs[i]->getCol()});
        savedStates[i] = leafInputs[i]->isOn();
    }

    // 3. Sweep all 2^N binary combinations
    const int totalRows = (1 << n);
    data.rows.reserve(static_cast<std::size_t>(totalRows));
    data.outputs.reserve(static_cast<std::size_t>(totalRows));

    for (int mask = 0; mask < totalRows; ++mask) {
        std::vector<bool> rowVals(n, false);
        for (std::size_t i = 0; i < n; ++i) {
            bool bit = ((mask >> (n - 1 - i)) & 1) != 0;
            rowVals[i] = bit;
            leafInputs[i]->setOn(bit);
        }
        grid.simulate();
        data.rows.push_back(rowVals);
        data.outputs.push_back(readPinOutput(targetPin));
    }

    // 4. Restore original live switch states and compute current active row index
    for (std::size_t i = 0; i < n; ++i) {
        leafInputs[i]->setOn(savedStates[i]);
    }
    grid.simulate();
    updateActiveRow(grid, data);

    return data;
}

// Updates `data.activeRowIndex` to highlight whichever truth-table row matches the current live Switch/Button states.
void TruthTableGenerator::updateActiveRow(const CircuitGrid& grid, TruthTableData& data) {
    if (!data.hasTable() || data.inputCells.empty()) {
        data.activeRowIndex = -1;
        return;
    }

    int mask = 0;
    const std::size_t n = data.inputCells.size();
    for (std::size_t i = 0; i < n; ++i) {
        Component* comp = grid.getComponentAt(data.inputCells[i].first, data.inputCells[i].second);
        const Switch* sw = dynamic_cast<const Switch*>(comp);
        if (sw == nullptr) {
            data.activeRowIndex = -1;
            return;
        }
        if (sw->isOn()) {
            mask |= (1 << (n - 1 - i));
        }
    }
    data.activeRowIndex = mask;
}

// Stream insertion operator overload: prints a formatted ASCII truth table (headers + 2^N binary rows).
std::ostream& operator<<(std::ostream& os, const TruthTableData& tt) {
    os << "Truth Table: " << tt.targetTitle << "\n";
    if (!tt.hasTable()) {
        os << "  (" << tt.statusNote << ")\n";
        return os;
    }
    for (std::size_t c = 0; c < tt.inputLabels.size(); ++c) {
        os << tt.inputLabels[c] << " ";
    }
    os << "| OUT\n";
    for (std::size_t r = 0; r < tt.rows.size(); ++r) {
        for (std::size_t c = 0; c < tt.rows[r].size(); ++c) {
            os << (tt.rows[r][c] ? "1 " : "0 ");
        }
        os << "|  " << (tt.outputs[r] ? "1" : "0") << "\n";
    }
    return os;
}
