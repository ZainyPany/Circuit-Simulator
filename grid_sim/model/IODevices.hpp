#pragma once
#include <string>
#include "grid_sim/model/Component.hpp"

// Abstract base for Input / Output components
class IONode : public Component {
public:
    IONode(const std::string& type, const std::string& label, int row, int col);
    virtual ~IONode();
};

// Toggle Switch: click to flip ON/OFF. Outputs the board's Fixed 5V voltage when ON.
class Switch : public IONode {
protected:
    bool active;
    float supplyVoltage;

public:
    Switch(const std::string& type, const std::string& label, int row, int col);

    bool isOn() const;
    void setOn(bool value);
    void setSupplyVoltage(float volts);

    void onClick() override;
    void evaluate() override;
    Pin* getOutputPin() const;
};

// Tactile Push Button (inherits Switch for click-to-toggle ease on desktop)
class PushButton : public Switch {
public:
    PushButton(int row = 0, int col = 0);
};

// LED indicator with realistic forward voltage threshold and >5.5V burnout warning
class LED : public IONode {
public:
    enum class Color { Red, Green, Blue };

private:
    Color color;
    bool lit;
    float forwardVoltage;

public:
    LED(Color ledColor, int row = 0, int col = 0);

    Color getColor() const;
    bool isLit() const;
    float getForwardVoltage() const;

    void evaluate() override;
    Pin* getInputPin() const;
};
