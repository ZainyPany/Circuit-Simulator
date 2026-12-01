#include "grid_sim/model/ComponentFactory.hpp"
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/Gates.hpp"
#include "grid_sim/model/IODevices.hpp"

// Factory Method (Open/Closed + Dependency Inversion): creates and returns a new Component subclass
// matching the selected ComponentKind at grid cell (row, col).
std::unique_ptr<Component> ComponentFactory::create(ComponentKind kind, int row, int col) {
    switch (kind) {
        case ComponentKind::PushButton:   return std::unique_ptr<Component>(new PushButton(row, col));
        case ComponentKind::ToggleSwitch: return std::unique_ptr<Component>(new Switch("SWITCH", "SW", row, col));
        case ComponentKind::AndGate:      return std::unique_ptr<Component>(new AndGate(row, col));
        case ComponentKind::OrGate:       return std::unique_ptr<Component>(new OrGate(row, col));
        case ComponentKind::NotGate:      return std::unique_ptr<Component>(new NotGate(row, col));
        case ComponentKind::XorGate:      return std::unique_ptr<Component>(new XorGate(row, col));
        case ComponentKind::NorGate:      return std::unique_ptr<Component>(new NorGate(row, col));
        case ComponentKind::IC7408:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7408_AND, row, col));
        case ComponentKind::IC7432:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7432_OR,  row, col));
        case ComponentKind::IC7404:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7404_NOT, row, col));
        case ComponentKind::IC7486:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7486_XOR, row, col));
        case ComponentKind::IC7402:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7402_NOR, row, col));
        case ComponentKind::RedLED:       return std::unique_ptr<Component>(new LED(LED::Color::Red,   row, col));
        case ComponentKind::GreenLED:     return std::unique_ptr<Component>(new LED(LED::Color::Green, row, col));
        case ComponentKind::BlueLED:      return std::unique_ptr<Component>(new LED(LED::Color::Blue,  row, col));
    }
    return nullptr;
}

// Returns the human-readable menu label for a ComponentKind (used by SideMenu and status messages).
std::string ComponentFactory::displayName(ComponentKind kind) {
    switch (kind) {
        case ComponentKind::PushButton:   return "Push Button";
        case ComponentKind::ToggleSwitch: return "Toggle Switch";
        case ComponentKind::AndGate:      return "AND Gate";
        case ComponentKind::OrGate:       return "OR Gate";
        case ComponentKind::NotGate:      return "NOT Gate";
        case ComponentKind::XorGate:      return "XOR Gate";
        case ComponentKind::NorGate:      return "NOR Gate";
        case ComponentKind::IC7408:       return "7408 (AND IC)";
        case ComponentKind::IC7432:       return "7432 (OR IC)";
        case ComponentKind::IC7404:       return "7404 (NOT IC)";
        case ComponentKind::IC7486:       return "7486 (XOR IC)";
        case ComponentKind::IC7402:       return "7402 (NOR IC)";
        case ComponentKind::RedLED:       return "Red LED";
        case ComponentKind::GreenLED:     return "Green LED";
        case ComponentKind::BlueLED:      return "Blue LED";
    }
    return "Unknown";
}
