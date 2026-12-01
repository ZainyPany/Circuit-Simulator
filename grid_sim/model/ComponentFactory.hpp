#pragma once
#include <memory>
#include <string>
#include "grid_sim/model/Component.hpp"

enum class ComponentKind {
    // Inputs
    PushButton,
    ToggleSwitch,
    // Single Logic Gates
    AndGate,
    OrGate,
    NotGate,
    XorGate,
    NorGate,
    // 14-Pin DIP ICs
    IC7408,
    IC7432,
    IC7404,
    IC7486,
    IC7402,
    // Outputs
    RedLED,
    GreenLED,
    BlueLED
};

// Factory isolating concrete component construction (Dependency Inversion + Open/Closed).
class ComponentFactory {
public:
    static std::unique_ptr<Component> create(ComponentKind kind, int row, int col);
    static std::string displayName(ComponentKind kind);
};
