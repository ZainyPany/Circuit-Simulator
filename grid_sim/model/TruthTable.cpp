#include "grid_sim/model/TruthTable.hpp"
#include <algorithm>
#include <set>
#include "grid_sim/model/IODevices.hpp"

// Helper: reads the single boolean output value of the target node after a simulation pass.
static bool readTargetOutput(const Component* target) {
    if (target == nullptr) return false;

    if (const LED* led = dynamic_cast<const LED*>(target)) {
        return led->isLit();
    }
    if (const LogicProbe* probe = dynamic_cast<const LogicProbe*>(target)) {
        return probe->isHigh();
    }

    // For LogicGates, Switches, or DIP ICs: read the first driven (or first available) output pin
    std::vector<Pin*> outs = target->getOutputPins();
    for (std::size_t i = 0; i < outs.size(); ++i) {
        if (outs[i]->isDriven()) {
            return outs[i]->isHigh();
        }
    }
    return outs.empty() ? false : outs[0]->isHigh();
}

// Walks backward from `target` through all incoming wires (DFS) to locate leaf Switch/PushButton/Clock
// input nodes, tests all 2^N input combinations via grid.simulate(), and restores original states.
TruthTableData TruthTableGenerator::generate(CircuitGrid& grid, Component* target) {
    TruthTableData data;
    if (target == nullptr) {
        data.statusNote = "Click any Gate, LED, or Probe on the grid to inspect its truth table.";
        return data;
    }

    data.targetTitle = target->getLabel() + " (" +
                       std::to_string(target->getRow() + 1) + "," +
                       std::to_string(target->getCol() + 1) + ")";

    // 1. Backward DFS from `target` to discover all reachable leaf Switch/PushButton/Clock nodes
    std::set<Component*> visited;
    std::vector<Component*> stack;
    std::vector<Switch*> leafInputs;

    visited.insert(target);
    stack.push_back(target);

    const std::vector<std::unique_ptr<Wire>>& wires = grid.getWires();
    while (!stack.empty()) {
        Component* cur = stack.back();
        stack.pop_back();

        Switch* sw = dynamic_cast<Switch*>(cur);
        if (sw != nullptr) {
            leafInputs.push_back(sw);
            continue;
        }

        for (std::size_t w = 0; w < wires.size(); ++w) {
            if (wires[w]->getDestination()->getOwner() == cur) {
                Component* upstream = wires[w]->getSource()->getOwner();
                if (upstream != nullptr && visited.find(upstream) == visited.end()) {
                    visited.insert(upstream);
                    stack.push_back(upstream);
                }
            }
        }
    }

    if (leafInputs.empty()) {
        data.statusNote = "Wire 1-4 Buttons, Switches, or Clocks to this node for its truth table.";
        return data;
    }
    if (leafInputs.size() > MAX_INPUTS) {
        data.statusNote = "Found " + std::to_string(leafInputs.size()) +
                          " inputs (max 4 shown in table).";
        return data;
    }

    // 2. Sort leaf inputs consistently (top-to-bottom, left-to-right) so A, B, C, D stay ordered
    std::sort(leafInputs.begin(), leafInputs.end(), [](const Switch* a, const Switch* b) {
        if (a->getRow() != b->getRow()) return a->getRow() < b->getRow();
        return a->getCol() < b->getCol();
    });

    const std::size_t n = leafInputs.size();
    std::vector<bool> savedStates(n, false);
    int currentMask = 0;

    for (std::size_t i = 0; i < n; ++i) {
        char letter = static_cast<char>('A' + i);
        data.inputLabels.push_back(std::string(1, letter));
        savedStates[i] = leafInputs[i]->isOn();
        if (savedStates[i]) {
            currentMask |= (1 << (n - 1 - i));
        }
    }
    data.activeRowIndex = currentMask;

    // 3. Evaluate all 2^N binary combinations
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
        data.outputs.push_back(readTargetOutput(target));
    }

    // 4. Restore original live switch states so user's circuit is completely untouched
    for (std::size_t i = 0; i < n; ++i) {
        leafInputs[i]->setOn(savedStates[i]);
    }
    grid.simulate();

    return data;
}
