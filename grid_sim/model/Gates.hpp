#pragma once
#include <vector>
#include "grid_sim/model/LogicGate.hpp"

class AndGate : public LogicGate {
public:
    AndGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class OrGate : public LogicGate {
public:
    OrGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class NotGate : public LogicGate {
public:
    NotGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class NandGate : public LogicGate {
public:
    NandGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class NorGate : public LogicGate {
public:
    NorGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class XorGate : public LogicGate {
public:
    XorGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};

class XnorGate : public LogicGate {
public:
    XnorGate(int row = 0, int col = 0);
    bool computeOutput(const std::vector<bool>& inputs) const override;
};
