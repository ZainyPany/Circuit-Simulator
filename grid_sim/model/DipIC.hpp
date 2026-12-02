#pragma once
#include <memory>
#include <string>
#include <vector>
#include "grid_sim/model/Component.hpp"
#include "grid_sim/model/LogicGate.hpp"

enum class DipICType {
    IC7408_AND,
    IC7432_OR,
    IC7404_NOT,
    IC7400_NAND,
    IC7402_NOR,
    IC7486_XOR,
    IC74266_XNOR
};

struct DipGateMap {
    int in1; // 1-based pin number
    int in2; // 1-based pin number (0 for 1-input NOT)
    int out; // 1-based pin number
};

// Authentic 14-pin DIP TTL IC placed in a single grid cell.
// Composes internal LogicGate objects; enforces Pin 14 = VCC and Pin 7 = GND.
class DipIC : public Component {
private:
    DipICType icType;
    bool powered;
    std::vector<DipGateMap> pinMaps;
    std::vector<std::unique_ptr<LogicGate>> internalGates;

    void buildInternalStructure();

public:
    DipIC(DipICType type, int row = 0, int col = 0);

    DipICType getICType() const;
    bool isPowered() const;

    // Returns ONLY the input pin(s) belonging to the single internal gate that drives `outputPin`
    // (used by pin-level TruthTable backward DFS so sibling gates on the same chip are excluded).
    std::vector<const Pin*> getUpstreamInputPinsFor(const Pin* outputPin) const;

    void evaluate() override;
};
