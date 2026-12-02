#include "grid_sim/model/Pin.hpp"
#include <iomanip>

// Initializes a pin with its direction (Input/Output), role (Signal/Vcc/Gnd),
// human-readable label, and back-pointer to its owning Component.
Pin::Pin(Direction dir, Role pinRole, const std::string& pinLabel, Component* ownerComp)
    : direction(dir),
      role(pinRole),
      voltage(0.0f),
      driven(false),
      connectedToGnd(false),
      label(pinLabel),
      owner(ownerComp) {}

// Returns whether this pin is an Input or Output.
Pin::Direction Pin::getDirection() const {
    return direction;
}

// Returns the electrical role of this pin (Signal, Vcc, or Gnd).
Pin::Role Pin::getRole() const {
    return role;
}

// Returns the current analog voltage (in Volts) on this pin.
float Pin::getVoltage() const {
    return voltage;
}

// Sets the pin's voltage, clamping any negative value to 0.0V.
void Pin::setVoltage(float v) {
    voltage = (v < 0.0f) ? 0.0f : v;
}

// Returns true if an active source or wire is currently driving this pin.
bool Pin::isDriven() const {
    return driven;
}

// Marks whether this pin is being actively driven by a source.
void Pin::setDriven(bool value) {
    driven = value;
}

// Returns true if this pin is electrically connected to an active GND terminal.
bool Pin::isConnectedToGnd() const {
    return connectedToGnd;
}

// Marks whether this pin is connected to an active GND reference.
void Pin::setConnectedToGnd(bool value) {
    connectedToGnd = value;
}

// Returns true when voltage meets or exceeds the TTL HIGH threshold (>= 2.0V).
bool Pin::isHigh() const {
    return voltage >= VoltageRules::HIGH_MIN;
}

// Returns true when voltage is within the TTL LOW threshold (<= 0.8V).
bool Pin::isLow() const {
    return voltage <= VoltageRules::LOW_MAX;
}

// Returns true when a driven pin falls in the undefined TTL zone (0.8V to 2.0V).
bool Pin::isUndefined() const {
    return driven && voltage > VoltageRules::LOW_MAX && voltage < VoltageRules::HIGH_MIN;
}

// Returns true when voltage exceeds the safe 5.5V limit (triggers burnout warning).
bool Pin::isOvervoltage() const {
    return voltage > VoltageRules::SAFE_MAX;
}

// Drives this pin to standard digital 5.0V (HIGH) or 0.0V (LOW).
void Pin::setDigitalState(bool high) {
    driven = true;
    voltage = high ? VoltageRules::NOMINAL_5V : 0.0f;
}

// Clears an input pin to 0V/undriven before each simulation cycle so removed wires do not leave stale values.
void Pin::resetInput() {
    voltage = 0.0f;
    driven = false;
    connectedToGnd = false;
}

// Returns the pin's display/tooltip label (e.g., "AND In A" or "7408 AND Pin 14 (VCC +5V)").
const std::string& Pin::getLabel() const {
    return label;
}

// Returns the Component that owns this pin (nullptr for PowerSupply pins).
Component* Pin::getOwner() const {
    return owner;
}

// Updates the back-pointer to the owning Component (called when a Component is moved).
void Pin::setOwner(Component* ownerComp) {
    owner = ownerComp;
}

// Stream insertion operator overload: prints pin label, voltage, and HIGH/LOW state (e.g. "AND Out Y: 5.0V [HIGH]").
std::ostream& operator<<(std::ostream& os, const Pin& pin) {
    os << pin.label << ": " << std::fixed << std::setprecision(1) << pin.voltage << "V "
       << (pin.isHigh() ? "[HIGH]" : "[LOW]");
    return os;
}
