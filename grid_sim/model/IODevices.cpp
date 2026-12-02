#include "grid_sim/model/IODevices.hpp"
#include <iomanip>
#include <sstream>

// Helper: formats a voltage value with 1 decimal place (e.g., "1.8V") for LED warning text.
static std::string fmtV(float v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v << "V";
    return oss.str();
}

// ============================================================================
// IONode
// ============================================================================

// Base constructor for all input/output devices (Switch, PushButton, ClockSource, LED, LogicProbe).
IONode::IONode(const std::string& type, const std::string& label, int row, int col)
    : Component(type, label, row, col) {}

// Virtual destructor for IONode subclasses.
IONode::~IONode() {}

// ============================================================================
// Switch, PushButton & ClockSource
// ============================================================================

// Constructs a Toggle Switch (or base for PushButton/Clock) with 1 Output pin, initially OFF (0V).
Switch::Switch(const std::string& type, const std::string& label, int row, int col)
    : IONode(type, label, row, col), active(false), supplyVoltage(VoltageRules::NOMINAL_5V) {
    addPin(Pin::Direction::Output, Pin::Role::Signal, label + " Out");
}

// Returns true if the switch/button is currently turned ON.
bool Switch::isOn() const { return active; }

// Programmatically sets the switch ON or OFF.
void Switch::setOn(bool value) { active = value; }

// Sets the voltage sourced from the board's Fixed 5V supply channel (0V if Fixed 5V is turned OFF).
void Switch::setSupplyVoltage(float volts) { supplyVoltage = volts; }

// Polymorphic click handler: flips the switch/button between ON and OFF when clicked on the grid.
void Switch::onClick() {
    active = !active;
}

// Drives the Output pin to supplyVoltage (5V) when ON, or 0.0V when OFF.
void Switch::evaluate() {
    health = HealthStatus::Ok;
    warningMessage.clear();
    Pin* out = getOutputPin();
    if (out != nullptr) {
        out->setDriven(true);
        out->setVoltage(active ? supplyVoltage : 0.0f);
    }
}

// Returns this switch's single Output pin.
Pin* Switch::getOutputPin() const {
    std::vector<Pin*> outs = getOutputPins();
    return outs.empty() ? nullptr : outs[0];
}

// Constructs a Push Button (reuses Switch behavior with label "BTN").
PushButton::PushButton(int row, int col)
    : Switch("PUSH_BTN", "BTN", row, col) {}

// Constructs a 1Hz Clock generator that automatically flips HIGH/LOW every 0.5 seconds.
ClockSource::ClockSource(int row, int col, float periodSeconds)
    : Switch("CLOCK", "CLK 1Hz", row, col),
      halfPeriod(periodSeconds * 0.5f),
      timer(0.0f),
      running(true) {}

// Advances the internal clock timer by dt seconds; flips state and returns true when a half-period elapses.
bool ClockSource::tick(float dt) {
    if (!running) return false;
    timer += dt;
    if (timer >= halfPeriod) {
        timer -= halfPeriod;
        active = !active;
        return true;
    }
    return false;
}

// Returns true if the clock is actively oscillating (not paused).
bool ClockSource::isRunning() const {
    return running;
}

// Clicking the Clock pauses or resumes oscillation.
void ClockSource::onClick() {
    running = !running;
}

// ============================================================================
// LED
// ============================================================================

// Helper: maps LED::Color enum to its short grid label.
static std::string ledColorName(LED::Color c) {
    if (c == LED::Color::Red)    return "RED LED";
    if (c == LED::Color::Green)  return "GRN LED";
    if (c == LED::Color::Blue)   return "BLU LED";
    return "YEL LED";
}

// Helper: returns realistic forward turn-on voltage per LED color (Red 1.8V, Yellow 2.0V, Green 2.2V, Blue 3.0V).
static float ledForwardVoltage(LED::Color c) {
    if (c == LED::Color::Red)    return 1.8f;
    if (c == LED::Color::Yellow) return 2.0f;
    if (c == LED::Color::Green)  return 2.2f;
    return 3.0f;
}

// Constructs a Red, Green, Blue, or Yellow LED with 1 Input pin and its color-specific turn-on voltage.
LED::LED(Color ledColor, int row, int col)
    : IONode("LED", ledColorName(ledColor), row, col),
      color(ledColor),
      lit(false),
      forwardVoltage(ledForwardVoltage(ledColor)) {
    addPin(Pin::Direction::Input, Pin::Role::Signal, getLabel() + " In (+)");
}

// Returns the LED's color enum (Red, Green, Blue, or Yellow).
LED::Color LED::getColor() const { return color; }

// Returns true if the LED is currently glowing.
bool LED::isLit() const { return lit; }

// Returns the minimum voltage required to light this LED.
float LED::getForwardVoltage() const { return forwardVoltage; }

// Evaluates the input voltage: triggers Burnout if >5.5V, UnderVoltage if too weak to light,
// or turns the LED ON if voltage is within [forwardVoltage, 5.5V].
void LED::evaluate() {
    health = HealthStatus::Ok;
    warningMessage.clear();
    lit = false;

    Pin* in = getInputPin();
    if (in == nullptr) return;

    float v = in->getVoltage();
    std::string cellTag = "(" + std::to_string(getRow() + 1) + "," + std::to_string(getCol() + 1) + ")";

    if (in->isOvervoltage()) {
        health = HealthStatus::BurnedOut;
        warningMessage = "BURNOUT: " + getLabel() + " at " + cellTag +
                         " got " + fmtV(v) + " (>5.5V max)!";
        return;
    }

    if (in->isDriven() && v > 0.1f && v < forwardVoltage) {
        health = HealthStatus::UnderVoltage;
        warningMessage = "UNDER-VOLT: " + getLabel() + " at " + cellTag +
                         " got " + fmtV(v) + " (needs >= " + fmtV(forwardVoltage) + ")";
        return;
    }

    lit = (v >= forwardVoltage);
}

// Returns this LED's single Input pin.
Pin* LED::getInputPin() const {
    std::vector<Pin*> ins = getInputPins();
    return ins.empty() ? nullptr : ins[0];
}

// ============================================================================
// LogicProbe
// ============================================================================

// Constructs a Digital Logic Probe with 1 Input pin to display live 1/0 and voltage on the grid.
LogicProbe::LogicProbe(int row, int col)
    : IONode("PROBE", "PROBE", row, col), high(false), measuredVoltage(0.0f) {
    addPin(Pin::Direction::Input, Pin::Role::Signal, "Probe In");
}

// Returns true if the probed signal is TTL HIGH (>= 2.0V and not burned out).
bool LogicProbe::isHigh() const { return high; }

// Returns the measured analog voltage on the probe's input pin.
float LogicProbe::getMeasuredVoltage() const { return measuredVoltage; }

// Updates health warnings and reads the live voltage & binary logic level from the input pin.
void LogicProbe::evaluate() {
    updateHealthFromInputs();
    Pin* in = getInputPin();
    if (in == nullptr) {
        high = false;
        measuredVoltage = 0.0f;
        return;
    }
    measuredVoltage = in->getVoltage();
    high = (!isBurnedOut() && in->isHigh());
}

// Returns this probe's single Input pin.
Pin* LogicProbe::getInputPin() const {
    std::vector<Pin*> ins = getInputPins();
    return ins.empty() ? nullptr : ins[0];
}
