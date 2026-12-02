#pragma once
#include <ostream>
#include <string>
#include <utility>
#include <vector>
#include "grid_sim/model/CircuitGrid.hpp"

struct TruthTableData {
    std::string targetTitle;                       // e.g. "[C2] 7408 AND Pin 3"
    std::vector<std::string> inputLabels;          // Unique Cell IDs of leaf inputs, e.g. "A1", "B1"
    std::vector<std::pair<int, int>> inputCells;   // (row, col) of each leaf input for safe live highlighting
    std::vector<std::vector<bool>> rows;           // 2^N input combinations
    std::vector<bool> outputs;                     // Resulting state of ONLY the selected node pin
    int activeRowIndex;                            // Row matching current live input states (-1 if none)
    std::string statusNote;                        // Message shown when no table is generated

    TruthTableData() : activeRowIndex(-1) {}
    bool hasTable() const { return !rows.empty() && rows.size() == outputs.size(); }

    // Operator overloading: pretty-prints the entire Truth Table to any std::ostream (e.g. std::cout)
    friend std::ostream& operator<<(std::ostream& os, const TruthTableData& tt);
};

// Pin-level backward-DFS Truth Table generator:
// Traces ONLY the selected Pin upstream to its leaf Switch/PushButton/Clock cells
// (never mixing in other unrelated gates on the same 14-pin DIP IC).
class TruthTableGenerator {
public:
    static const std::size_t MAX_INPUTS = 4; // Up to 2^4 = 16 rows

    static std::string describePinNode(const Pin* pin);
    static TruthTableData generateForPin(CircuitGrid& grid, Pin* targetPin);
    static void updateActiveRow(const CircuitGrid& grid, TruthTableData& data);
};
