#pragma once
#include <string>
#include "grid_sim/model/Component.hpp"

// ----------------------------------------------------------------------------
// 2:1 Multiplexer (MUX)
//   Inputs : D0 (pin 0), D1 (pin 1), SEL (pin 2)
//   Output : Y  (pin 3)  -> Y = SEL ? D1 : D0
// ----------------------------------------------------------------------------
class Mux2to1 : public Component {
public:
    Mux2to1(int row = 0, int col = 0);
    void evaluate() override;
};

// ----------------------------------------------------------------------------
// 1:2 Demultiplexer (DEMUX)
//   Inputs  : IN (pin 0), SEL (pin 1)
//   Outputs : Y0 (pin 2), Y1 (pin 3)  -> routes IN to Y0 (SEL=0) or Y1 (SEL=1)
// ----------------------------------------------------------------------------
class Demux1to2 : public Component {
public:
    Demux1to2(int row = 0, int col = 0);
    void evaluate() override;
};

// ----------------------------------------------------------------------------
// 4-Bit SIPO Shift Register (Rising-Edge Triggered)
//   Inputs  : DATA (pin 0), CLK (pin 1), RST (pin 2)
//   Outputs : Q0..Q3 (pins 3..6)
//   Note    : latchClockEdge() is called once at the end of CircuitGrid::simulate()
//             so each rising clock edge shifts exactly 1 bit.
// ----------------------------------------------------------------------------
class ShiftRegister4 : public Component {
private:
    bool bits[4];
    bool prevClkHigh;

public:
    ShiftRegister4(int row = 0, int col = 0);

    bool getBit(int index) const;
    void latchClockEdge();
    void evaluate() override;
};

// ----------------------------------------------------------------------------
// 7-Segment Hex/BCD Display
//   Inputs : B3 (8), B2 (4), B1 (2), B0 (1)  (pins 0..3)
//   Displays digits 0-9 and A-F using 7 standard segments (a, b, c, d, e, f, g).
// ----------------------------------------------------------------------------
class SevenSegmentDisplay : public Component {
private:
    int value;           // 0..15
    bool segments[7];    // a, b, c, d, e, f, g

public:
    SevenSegmentDisplay(int row = 0, int col = 0);

    int getValue() const;
    bool isSegmentOn(int segIndex) const;
    void evaluate() override;
};
