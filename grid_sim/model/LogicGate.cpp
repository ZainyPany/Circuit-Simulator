#include "grid_sim/model/LogicGate.hpp"

// Creates a logic gate with `inputCount` labeled Input pins (A, B, ...) and 1 Output pin (Y).
LogicGate::LogicGate(const std::string& type, int inputCount, const std::string& label, int row, int col)
    : Component(type, label, row, col) {
    for (int i = 0; i < inputCount; ++i) {
        std::string pinName = label + " In " + std::string(1, static_cast<char>('A' + i));
        addPin(Pin::Direction::Input, Pin::Role::Signal, pinName);
    }
    addPin(Pin::Direction::Output, Pin::Role::Signal, label + " Out Y");
}

// Virtual destructor for LogicGate subclasses.
LogicGate::~LogicGate() {}

// Checks input health (burnout/weak voltage), converts input voltages to booleans,
// calls the subclass's computeOutput() truth table, and drives the output pin to 5V or 0V.
void LogicGate::evaluate() {
    updateHealthFromInputs();

    Pin* out = getOutputPin();
    if (out == nullptr) return;

    // Burned-out gate outputs 0V
    if (isBurnedOut()) {
        out->setDigitalState(false);
        return;
    }

    std::vector<Pin*> inPins = getInputPins();
    std::vector<bool> states;
    states.reserve(inPins.size());
    for (std::size_t i = 0; i < inPins.size(); ++i) {
        states.push_back(inPins[i]->isHigh());
    }

    out->setDigitalState(computeOutput(states));
}

// Returns this gate's single Output pin.
Pin* LogicGate::getOutputPin() const {
    std::vector<Pin*> outs = getOutputPins();
    return outs.empty() ? nullptr : outs[0];
}
