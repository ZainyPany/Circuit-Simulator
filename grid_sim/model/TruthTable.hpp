#pragma once
#include <string>
#include <vector>
#include "grid_sim/model/CircuitGrid.hpp"

struct TruthTableData {
    std::string targetTitle;
    std::vector<std::string> inputLabels; // e.g. "A(1,1)", "B(2,1)"
    std::vector<std::vector<bool>> rows;  // 2^N input combinations
    std::vector<bool> outputs;            // Resulting target output for each row
    int activeRowIndex;                   // Row matching current live circuit state (-1 if none)
    std::string statusNote;               // Explanatory note if table cannot be built

    TruthTableData() : activeRowIndex(-1) {}
    bool hasTable() const { return !rows.empty() && rows.size() == outputs.size(); }
};

// Generates a live Truth Table for any selected grid component by traversing backward
// through wires (DFS) to discover its leaf Switch/PushButton/Clock inputs.
class TruthTableGenerator {
public:
    static const std::size_t MAX_INPUTS = 4; // Up to 2^4 = 16 rows (instantaneous)

    static TruthTableData generate(CircuitGrid& grid, Component* target);
};
