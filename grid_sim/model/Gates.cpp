#include "grid_sim/model/Gates.hpp"

// Constructs a 2-input AND gate at grid cell (row, col).
AndGate::AndGate(int row, int col) : LogicGate("AND", 2, "AND", row, col) {}

// AND truth table: returns true only if every input is HIGH (1).
bool AndGate::computeOutput(const std::vector<bool>& inputs) const {
    if (inputs.empty()) return false;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (!inputs[i]) return false;
    }
    return true;
}

// Constructs a 2-input OR gate at grid cell (row, col).
OrGate::OrGate(int row, int col) : LogicGate("OR", 2, "OR", row, col) {}

// OR truth table: returns true if at least one input is HIGH (1).
bool OrGate::computeOutput(const std::vector<bool>& inputs) const {
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (inputs[i]) return true;
    }
    return false;
}

// Constructs a 1-input NOT inverter gate at grid cell (row, col).
NotGate::NotGate(int row, int col) : LogicGate("NOT", 1, "NOT", row, col) {}

// NOT truth table: inverts the single input (0 -> 1, 1 -> 0).
bool NotGate::computeOutput(const std::vector<bool>& inputs) const {
    if (inputs.empty()) return true;
    return !inputs[0];
}

// Constructs a 2-input NAND gate at grid cell (row, col).
NandGate::NandGate(int row, int col) : LogicGate("NAND", 2, "NAND", row, col) {}

// NAND truth table: returns false only when ALL inputs are HIGH (1).
bool NandGate::computeOutput(const std::vector<bool>& inputs) const {
    if (inputs.empty()) return true;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (!inputs[i]) return true;
    }
    return false;
}

// Constructs a 2-input NOR gate at grid cell (row, col).
NorGate::NorGate(int row, int col) : LogicGate("NOR", 2, "NOR", row, col) {}

// NOR truth table: returns true only when ALL inputs are LOW (0).
bool NorGate::computeOutput(const std::vector<bool>& inputs) const {
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        if (inputs[i]) return false;
    }
    return true;
}

// Constructs a 2-input XOR gate at grid cell (row, col).
XorGate::XorGate(int row, int col) : LogicGate("XOR", 2, "XOR", row, col) {}

// XOR truth table: returns true when an odd number of inputs are HIGH (A != B).
bool XorGate::computeOutput(const std::vector<bool>& inputs) const {
    bool result = false;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        result = (result != inputs[i]);
    }
    return result;
}

// Constructs a 2-input XNOR gate at grid cell (row, col).
XnorGate::XnorGate(int row, int col) : LogicGate("XNOR", 2, "XNOR", row, col) {}

// XNOR truth table: returns true when both inputs match (A == B).
bool XnorGate::computeOutput(const std::vector<bool>& inputs) const {
    bool xorVal = false;
    for (std::size_t i = 0; i < inputs.size(); ++i) {
        xorVal = (xorVal != inputs[i]);
    }
    return !xorVal;
}
