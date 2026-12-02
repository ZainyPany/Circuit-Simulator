#pragma once
#include <memory>
#include <ostream>
#include <string>
#include <vector>
#include "grid_sim/model/Pin.hpp"

enum class HealthStatus {
    Ok,
    UnderVoltage,
    BurnedOut
};

// Abstract base class for every component placed in a cell of the 8x8 grid.
// Single Responsibility: logic & state only (zero SFML rendering code).
class Component {
private:
    static int nextId;
    int id;
    std::string label;
    std::string deviceType;
    int gridRow;
    int gridCol;

protected:
    std::vector<std::unique_ptr<Pin>> pins;
    HealthStatus health;
    std::string warningMessage;

    Pin* addPin(Pin::Direction dir, Pin::Role role = Pin::Role::Signal, const std::string& pinLabel = "");
    void updateHealthFromInputs();

public:
    Component(const std::string& type, const std::string& compLabel, int row, int col);
    virtual ~Component();

    Component(Component&& other) noexcept;
    Component& operator=(Component&& other) noexcept;
    Component(const Component&) = delete;
    Component& operator=(const Component&) = delete;

    int getId() const;
    const std::string& getLabel() const;
    const std::string& getDeviceType() const;

    int getRow() const;
    int getCol() const;
    std::string getCellId() const;
    static std::string makeCellId(int row, int col);
    void setGridCell(int row, int col);

    HealthStatus getHealth() const;
    const std::string& getWarningMessage() const;
    bool isBurnedOut() const;

    std::vector<Pin*> getInputPins() const;
    std::vector<Pin*> getOutputPins() const;
    Pin* getPin(std::size_t index) const;
    std::size_t getPinCount() const;

    // Interactive click hook (e.g., PushButton / ToggleSwitch override this)
    virtual void onClick();

    // Pure virtual logic evaluation
    virtual void evaluate() = 0;

    // Operator overloading: identity comparison by unique ID & stream output formatting
    bool operator==(const Component& other) const;
    bool operator!=(const Component& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Component& comp);
};
