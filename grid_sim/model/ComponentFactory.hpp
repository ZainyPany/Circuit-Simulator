#pragma once
#include <memory>
#include <string>
#include "grid_sim/model/Component.hpp"

enum class ComponentKind {
    // Inputs
    PushButton,
    ToggleSwitch,
    Clock1Hz,
    // Single Logic Gates
    AndGate,
    OrGate,
    NotGate,
    NandGate,
    NorGate,
    XorGate,
    XnorGate,
    // 14-Pin DIP ICs
    IC7408,
    IC7432,
    IC7404,
    IC7400,
    IC7402,
    IC7486,
    IC74266,
    // MSI & Sequential Modules
    Mux2to1,
    Demux1to2,
    ShiftRegister4,
    // Outputs
    RedLED,
    GreenLED,
    BlueLED,
    YellowLED,
    LogicProbe,
    SevenSegment
};

// Factory isolating concrete component construction (Dependency Inversion + Open/Closed).
class ComponentFactory {
public:
    static std::unique_ptr<Component> create(ComponentKind kind, int row, int col);
    static std::string displayName(ComponentKind kind);
};
