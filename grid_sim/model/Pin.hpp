#pragma once
#include <ostream>
#include <string>

class Component;

// TTL voltage thresholds used across the simulator
namespace VoltageRules {
    const float LOW_MAX  = 0.8f;  // <= 0.8V  -> Logic 0 (LOW)
    const float HIGH_MIN = 2.0f;  // >= 2.0V  -> Logic 1 (HIGH)
    const float SAFE_MAX = 5.5f;  // >  5.5V  -> Overvoltage / Burnout Warning!
    const float NOMINAL_5V = 5.0f;
}

class Pin {
public:
    enum class Direction { Input, Output };
    enum class Role { Signal, Vcc, Gnd };

private:
    Direction direction;
    Role role;
    float voltage;
    bool driven;
    bool connectedToGnd;
    std::string label;
    Component* owner;

public:
    Pin(Direction dir, Role pinRole = Role::Signal,
        const std::string& pinLabel = "", Component* ownerComp = nullptr);

    Direction getDirection() const;
    Role getRole() const;

    float getVoltage() const;
    void setVoltage(float v);

    bool isDriven() const;
    void setDriven(bool value);

    bool isConnectedToGnd() const;
    void setConnectedToGnd(bool value);

    // Digital TTL interpretation of current voltage
    bool isHigh() const;
    bool isLow() const;
    bool isUndefined() const;
    bool isOvervoltage() const;

    // Convenience helper for pure digital outputs (5.0V or 0.0V)
    void setDigitalState(bool high);

    // Resets an input pin before a new simulation pass
    void resetInput();

    const std::string& getLabel() const;
    Component* getOwner() const;
    void setOwner(Component* ownerComp);

    // Operator overloading: formats pin name, voltage, and logic state to an output stream
    friend std::ostream& operator<<(std::ostream& os, const Pin& pin);
};
