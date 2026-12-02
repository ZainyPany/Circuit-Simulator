#include "grid_sim/model/Component.hpp"
#include <iomanip>
#include <sstream>

int Component::nextId = 1;

// Helper: formats a float voltage to 1 decimal place (e.g., 6.5 -> "6.5V") for warning messages.
static std::string formatVolts(float v) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << v << "V";
    return oss.str();
}

// Base constructor: assigns a unique auto-incrementing ID, device type, label, and 5x5 grid cell.
Component::Component(const std::string& type, const std::string& compLabel, int row, int col)
    : id(nextId++),
      label(compLabel),
      deviceType(type),
      gridRow(row),
      gridCol(col),
      health(HealthStatus::Ok) {}

// Virtual destructor so derived components clean up safely through base Component pointers.
Component::~Component() {}

// Move constructor: transfers owned pins and fixes each pin's owner pointer to the new address.
Component::Component(Component&& other) noexcept
    : id(other.id),
      label(std::move(other.label)),
      deviceType(std::move(other.deviceType)),
      gridRow(other.gridRow),
      gridCol(other.gridCol),
      pins(std::move(other.pins)),
      health(other.health),
      warningMessage(std::move(other.warningMessage)) {
    for (std::size_t i = 0; i < pins.size(); ++i) {
        if (pins[i]) pins[i]->setOwner(this);
    }
}

// Move assignment operator: safely transfers ownership of pins and refreshes their owner pointers.
Component& Component::operator=(Component&& other) noexcept {
    if (this != &other) {
        id = other.id;
        label = std::move(other.label);
        deviceType = std::move(other.deviceType);
        gridRow = other.gridRow;
        gridCol = other.gridCol;
        pins = std::move(other.pins);
        health = other.health;
        warningMessage = std::move(other.warningMessage);
        for (std::size_t i = 0; i < pins.size(); ++i) {
            if (pins[i]) pins[i]->setOwner(this);
        }
    }
    return *this;
}

// Allocates a new Pin owned by this Component (Composition) and returns a raw pointer to it.
Pin* Component::addPin(Pin::Direction dir, Pin::Role role, const std::string& pinLabel) {
    std::unique_ptr<Pin> p(new Pin(dir, role, pinLabel, this));
    Pin* raw = p.get();
    pins.push_back(std::move(p));
    return raw;
}

// Inspects all input pins of this component to detect Overvoltage (>5.5V Burnout) or weak TTL signals (0.8V-2.0V).
void Component::updateHealthFromInputs() {
    health = HealthStatus::Ok;
    warningMessage.clear();

    std::string cellTag = "[" + getCellId() + "]";

    for (std::size_t i = 0; i < pins.size(); ++i) {
        const Pin* p = pins[i].get();
        if (p->getDirection() != Pin::Direction::Input) continue;

        if (p->isOvervoltage()) {
            health = HealthStatus::BurnedOut;
            warningMessage = "OVERVOLTAGE: " + label + " " + cellTag +
                             " received " + formatVolts(p->getVoltage()) + " (>5.5V)!";
            return;
        }
        if (p->isUndefined() && health == HealthStatus::Ok) {
            health = HealthStatus::UnderVoltage;
            warningMessage = "WEAK SIGNAL: " + label + " " + cellTag +
                             " got " + formatVolts(p->getVoltage()) + " (undefined 0.8V-2.0V)";
        }
    }
}

// Returns this component's unique numeric ID.
int Component::getId() const { return id; }

// Returns the short display label shown on the grid (e.g., "AND", "7408 AND", "RED LED").
const std::string& Component::getLabel() const { return label; }

// Returns the category/type tag used by the renderer (e.g., "DIP_IC", "LED", "PUSH_BTN", "AND").
const std::string& Component::getDeviceType() const { return deviceType; }

// Returns the 0-based grid row (0..4).
int Component::getRow() const { return gridRow; }

// Returns the 0-based grid column (0..4).
int Component::getCol() const { return gridCol; }

// Formats a (row, col) coordinate into a unique Cell ID ("A1" through "E5").
std::string Component::makeCellId(int row, int col) {
    char rowLetter = static_cast<char>('A' + row);
    return std::string(1, rowLetter) + std::to_string(col + 1);
}

// Returns this placed component's unique Cell ID (e.g., "A1", "C3", "E5").
std::string Component::getCellId() const {
    return makeCellId(gridRow, gridCol);
}

// Updates the component's stored grid cell position.
void Component::setGridCell(int row, int col) {
    gridRow = row;
    gridCol = col;
}

// Returns current electrical health status (Ok, UnderVoltage, or BurnedOut).
HealthStatus Component::getHealth() const { return health; }

// Returns the active human-readable warning string (empty if healthy).
const std::string& Component::getWarningMessage() const { return warningMessage; }

// Returns true if this component is currently burned out by overvoltage (>5.5V).
bool Component::isBurnedOut() const { return health == HealthStatus::BurnedOut; }

// Collects and returns pointers to all Input pins owned by this component.
std::vector<Pin*> Component::getInputPins() const {
    std::vector<Pin*> result;
    for (std::size_t i = 0; i < pins.size(); ++i) {
        if (pins[i]->getDirection() == Pin::Direction::Input) {
            result.push_back(pins[i].get());
        }
    }
    return result;
}

// Collects and returns pointers to all Output pins owned by this component.
std::vector<Pin*> Component::getOutputPins() const {
    std::vector<Pin*> result;
    for (std::size_t i = 0; i < pins.size(); ++i) {
        if (pins[i]->getDirection() == Pin::Direction::Output) {
            result.push_back(pins[i].get());
        }
    }
    return result;
}

// Returns the pin at the given 0-based index, or nullptr if out of range.
Pin* Component::getPin(std::size_t index) const {
    if (index >= pins.size()) return nullptr;
    return pins[index].get();
}

// Returns total number of pins on this component (e.g., 1 for LED, 3 for AND, 14 for DipIC).
std::size_t Component::getPinCount() const {
    return pins.size();
}

// Default click handler (no-op); overridden by Switch/PushButton to toggle state when clicked.
void Component::onClick() {}

// Equality operator overload: two components are equal iff they share the same unique auto-generated ID.
bool Component::operator==(const Component& other) const {
    return id == other.id;
}

// Inequality operator overload: negation of operator==.
bool Component::operator!=(const Component& other) const {
    return !(*this == other);
}

// Stream insertion operator overload: prints "[CellID] Label (ID #n)" for debugging/logging.
std::ostream& operator<<(std::ostream& os, const Component& comp) {
    os << "[" << comp.getCellId() << "] " << comp.label << " (ID #" << comp.id << ")";
    return os;
}
