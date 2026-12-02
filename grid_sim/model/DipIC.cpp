#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/Gates.hpp"

// Helper: maps a DipICType enum to its standard 74xx chip name.
static std::string dipLabel(DipICType t) {
    switch (t) {
        case DipICType::IC7408_AND:   return "7408 AND";
        case DipICType::IC7432_OR:    return "7432 OR";
        case DipICType::IC7404_NOT:   return "7404 NOT";
        case DipICType::IC7400_NAND:  return "7400 NAND";
        case DipICType::IC7402_NOR:   return "7402 NOR";
        case DipICType::IC7486_XOR:   return "7486 XOR";
        case DipICType::IC74266_XNOR: return "74266 XNOR";
    }
    return "DIP IC";
}

// Constructs an authentic 14-pin DIP IC at grid cell (row, col) and builds its internal gates & pins.
DipIC::DipIC(DipICType type, int row, int col)
    : Component("DIP_IC", dipLabel(type), row, col), icType(type), powered(false) {
    buildInternalStructure();
}

// Populates internalGates (Composition) using real 74xx datasheet pinouts and creates all 14 DIP pins
// (Pin 14 = VCC input, Pin 7 = GND input, remaining 12 pins = gate inputs/outputs).
void DipIC::buildInternalStructure() {
    pinMaps.clear();
    internalGates.clear();

    if (icType == DipICType::IC7404_NOT) {
        const DipGateMap hexMap[6] = {
            {1, 0, 2}, {3, 0, 4}, {5, 0, 6},
            {9, 0, 8}, {11, 0, 10}, {13, 0, 12}
        };
        for (int i = 0; i < 6; ++i) {
            pinMaps.push_back(hexMap[i]);
            internalGates.push_back(std::unique_ptr<LogicGate>(new NotGate()));
        }
    } else if (icType == DipICType::IC7402_NOR) {
        const DipGateMap norMap[4] = {
            {2, 3, 1}, {5, 6, 4}, {8, 9, 10}, {11, 12, 13}
        };
        for (int i = 0; i < 4; ++i) {
            pinMaps.push_back(norMap[i]);
            internalGates.push_back(std::unique_ptr<LogicGate>(new NorGate()));
        }
    } else if (icType == DipICType::IC74266_XNOR) {
        // Real 74266 Quad 2-Input XNOR pinout: outputs on pins 3, 4, 10, 11
        const DipGateMap xnorMap[4] = {
            {1, 2, 3}, {5, 6, 4}, {8, 9, 10}, {12, 13, 11}
        };
        for (int i = 0; i < 4; ++i) {
            pinMaps.push_back(xnorMap[i]);
            internalGates.push_back(std::unique_ptr<LogicGate>(new XnorGate()));
        }
    } else {
        // Standard quad pinout: 7408 (AND), 7432 (OR), 7400 (NAND), 7486 (XOR)
        const DipGateMap quadMap[4] = {
            {1, 2, 3}, {4, 5, 6}, {9, 10, 8}, {12, 13, 11}
        };
        for (int i = 0; i < 4; ++i) {
            pinMaps.push_back(quadMap[i]);
            if (icType == DipICType::IC7408_AND) {
                internalGates.push_back(std::unique_ptr<LogicGate>(new AndGate()));
            } else if (icType == DipICType::IC7432_OR) {
                internalGates.push_back(std::unique_ptr<LogicGate>(new OrGate()));
            } else if (icType == DipICType::IC7400_NAND) {
                internalGates.push_back(std::unique_ptr<LogicGate>(new NandGate()));
            } else {
                internalGates.push_back(std::unique_ptr<LogicGate>(new XorGate()));
            }
        }
    }

    // Create 14 pins in datasheet order (index 0 = Pin 1 ... index 13 = Pin 14)
    for (int pinNum = 1; pinNum <= 14; ++pinNum) {
        if (pinNum == 14) {
            addPin(Pin::Direction::Input, Pin::Role::Vcc, getLabel() + " Pin 14 (VCC +5V)");
            continue;
        }
        if (pinNum == 7) {
            addPin(Pin::Direction::Input, Pin::Role::Gnd, getLabel() + " Pin 7 (GND 0V)");
            continue;
        }

        bool isOut = false;
        std::string desc = getLabel() + " Pin " + std::to_string(pinNum);
        for (std::size_t g = 0; g < pinMaps.size(); ++g) {
            std::string gNum = std::to_string(g + 1);
            if (pinMaps[g].out == pinNum) {
                isOut = true;
                desc += " (Gate " + gNum + " Out Y)";
            } else if (pinMaps[g].in1 == pinNum) {
                desc += " (Gate " + gNum + " In A)";
            } else if (pinMaps[g].in2 == pinNum) {
                desc += " (Gate " + gNum + " In B)";
            }
        }
        addPin(isOut ? Pin::Direction::Output : Pin::Direction::Input, Pin::Role::Signal, desc);
    }
}

// Returns which 74xx IC model this chip represents.
DipICType DipIC::getICType() const { return icType; }

// Returns true when Pin 14 has valid VCC (2.0V-5.5V), Pin 7 is grounded, and the chip is not burned out.
bool DipIC::isPowered() const { return powered; }

// Given a specific output Pin on this DIP IC (e.g., Gate 1 Out = Pin 3), returns ONLY that internal gate's
// input Pin(s) (e.g., Pins 1 and 2) so TruthTable generation isolates just that node and ignores other gates on the chip.
std::vector<const Pin*> DipIC::getUpstreamInputPinsFor(const Pin* outputPin) const {
    std::vector<const Pin*> result;
    if (outputPin == nullptr) return result;

    for (std::size_t g = 0; g < pinMaps.size(); ++g) {
        const DipGateMap& m = pinMaps[g];
        if (getPin(static_cast<std::size_t>(m.out - 1)) == outputPin) {
            if (m.in1 > 0) result.push_back(getPin(static_cast<std::size_t>(m.in1 - 1)));
            if (m.in2 > 0) result.push_back(getPin(static_cast<std::size_t>(m.in2 - 1)));
            return result;
        }
    }
    return result;
}

// Checks overvoltage/weak-signal health and VCC/GND power; if powered, forwards pin inputs into
// each internal LogicGate, evaluates it, and drives the corresponding IC output pins.
void DipIC::evaluate() {
    updateHealthFromInputs();

    Pin* vccPin = getPin(13); // Pin 14
    Pin* gndPin = getPin(6);  // Pin 7

    bool hasVcc = (vccPin != nullptr && vccPin->isHigh() && !vccPin->isOvervoltage());
    bool hasGnd = (gndPin != nullptr && gndPin->isConnectedToGnd());
    powered = (!isBurnedOut() && hasVcc && hasGnd);

    float outHighVoltage = (vccPin != nullptr && vccPin->getVoltage() <= VoltageRules::SAFE_MAX)
                           ? vccPin->getVoltage()
                           : VoltageRules::NOMINAL_5V;

    for (std::size_t g = 0; g < internalGates.size(); ++g) {
        const DipGateMap& m = pinMaps[g];
        Pin* outPin = getPin(static_cast<std::size_t>(m.out - 1));
        if (outPin == nullptr) continue;

        if (!powered) {
            outPin->setDriven(false);
            outPin->setVoltage(0.0f);
            continue;
        }

        LogicGate* gate = internalGates[g].get();
        std::vector<Pin*> gateIns = gate->getInputPins();

        Pin* inA = getPin(static_cast<std::size_t>(m.in1 - 1));
        if (gateIns.size() >= 1 && inA != nullptr) {
            gateIns[0]->setVoltage(inA->getVoltage());
            gateIns[0]->setDriven(inA->isDriven());
        }
        if (gateIns.size() >= 2 && m.in2 > 0) {
            Pin* inB = getPin(static_cast<std::size_t>(m.in2 - 1));
            if (inB != nullptr) {
                gateIns[1]->setVoltage(inB->getVoltage());
                gateIns[1]->setDriven(inB->isDriven());
            }
        }

        gate->evaluate();
        Pin* gateOut = gate->getOutputPin();
        bool high = (gateOut != nullptr && gateOut->isHigh());
        outPin->setDriven(true);
        outPin->setVoltage(high ? outHighVoltage : 0.0f);
    }
}
