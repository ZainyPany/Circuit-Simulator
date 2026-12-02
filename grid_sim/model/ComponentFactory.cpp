#include "grid_sim/model/ComponentFactory.hpp"
#include "grid_sim/model/AdvancedModules.hpp"
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/Gates.hpp"
#include "grid_sim/model/IODevices.hpp"

// Factory Method (Open/Closed + Dependency Inversion): creates and returns a new Component subclass
// matching the selected ComponentKind at grid cell (row, col).
std::unique_ptr<Component> ComponentFactory::create(ComponentKind kind, int row, int col) {
    switch (kind) {
        case ComponentKind::PushButton:   return std::unique_ptr<Component>(new PushButton(row, col));
        case ComponentKind::ToggleSwitch: return std::unique_ptr<Component>(new Switch("SWITCH", "SW", row, col));
        case ComponentKind::Clock1Hz:     return std::unique_ptr<Component>(new ClockSource(row, col, 1.0f));
        case ComponentKind::AndGate:      return std::unique_ptr<Component>(new AndGate(row, col));
        case ComponentKind::OrGate:       return std::unique_ptr<Component>(new OrGate(row, col));
        case ComponentKind::NotGate:      return std::unique_ptr<Component>(new NotGate(row, col));
        case ComponentKind::NandGate:     return std::unique_ptr<Component>(new NandGate(row, col));
        case ComponentKind::NorGate:      return std::unique_ptr<Component>(new NorGate(row, col));
        case ComponentKind::XorGate:      return std::unique_ptr<Component>(new XorGate(row, col));
        case ComponentKind::XnorGate:     return std::unique_ptr<Component>(new XnorGate(row, col));
        case ComponentKind::IC7408:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7408_AND,   row, col));
        case ComponentKind::IC7432:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7432_OR,    row, col));
        case ComponentKind::IC7404:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7404_NOT,   row, col));
        case ComponentKind::IC7400:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7400_NAND,  row, col));
        case ComponentKind::IC7402:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7402_NOR,   row, col));
        case ComponentKind::IC7486:       return std::unique_ptr<Component>(new DipIC(DipICType::IC7486_XOR,   row, col));
        case ComponentKind::IC74266:      return std::unique_ptr<Component>(new DipIC(DipICType::IC74266_XNOR, row, col));
        case ComponentKind::Mux2to1:       return std::unique_ptr<Component>(new Mux2to1(row, col));
        case ComponentKind::Demux1to2:     return std::unique_ptr<Component>(new Demux1to2(row, col));
        case ComponentKind::ShiftRegister4:return std::unique_ptr<Component>(new ShiftRegister4(row, col));
        case ComponentKind::RedLED:        return std::unique_ptr<Component>(new LED(LED::Color::Red,    row, col));
        case ComponentKind::GreenLED:      return std::unique_ptr<Component>(new LED(LED::Color::Green,  row, col));
        case ComponentKind::BlueLED:       return std::unique_ptr<Component>(new LED(LED::Color::Blue,   row, col));
        case ComponentKind::YellowLED:     return std::unique_ptr<Component>(new LED(LED::Color::Yellow, row, col));
        case ComponentKind::LogicProbe:    return std::unique_ptr<Component>(new LogicProbe(row, col));
        case ComponentKind::SevenSegment:  return std::unique_ptr<Component>(new SevenSegmentDisplay(row, col));
    }
    return nullptr;
}

// Returns the compact menu label for a ComponentKind (used by SideMenu and status messages).
std::string ComponentFactory::displayName(ComponentKind kind) {
    switch (kind) {
        case ComponentKind::PushButton:    return "Push Btn";
        case ComponentKind::ToggleSwitch:  return "Switch";
        case ComponentKind::Clock1Hz:      return "Clock 1Hz";
        case ComponentKind::AndGate:       return "AND";
        case ComponentKind::OrGate:        return "OR";
        case ComponentKind::NotGate:       return "NOT";
        case ComponentKind::NandGate:      return "NAND";
        case ComponentKind::NorGate:       return "NOR";
        case ComponentKind::XorGate:       return "XOR";
        case ComponentKind::XnorGate:      return "XNOR";
        case ComponentKind::IC7408:        return "7408 AND";
        case ComponentKind::IC7432:        return "7432 OR";
        case ComponentKind::IC7404:        return "7404 NOT";
        case ComponentKind::IC7400:        return "7400 NAND";
        case ComponentKind::IC7402:        return "7402 NOR";
        case ComponentKind::IC7486:        return "7486 XOR";
        case ComponentKind::IC74266:       return "74266 XN";
        case ComponentKind::Mux2to1:       return "MUX 2:1";
        case ComponentKind::Demux1to2:     return "DEMUX 1:2";
        case ComponentKind::ShiftRegister4:return "Shift 4b";
        case ComponentKind::RedLED:        return "Red LED";
        case ComponentKind::GreenLED:      return "Grn LED";
        case ComponentKind::BlueLED:       return "Blu LED";
        case ComponentKind::YellowLED:     return "Yel LED";
        case ComponentKind::LogicProbe:    return "Probe 0/1";
        case ComponentKind::SevenSegment:  return "7-Seg Disp";
    }
    return "Unknown";
}
