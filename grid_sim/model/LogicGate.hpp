#pragma once
#include <string>
#include <vector>
#include "grid_sim/model/Component.hpp"

// Abstract intermediate base class for single-cell logic gates (Open/Closed Principle).
class LogicGate : public Component {
public:
    LogicGate(const std::string& type, int inputCount, const std::string& label, int row, int col);
    virtual ~LogicGate();

    void evaluate() override;
    virtual bool computeOutput(const std::vector<bool>& inputs) const = 0;

    Pin* getOutputPin() const;
};
