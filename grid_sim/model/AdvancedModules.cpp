#include "grid_sim/model/AdvancedModules.hpp"

// ============================================================================
// Mux2to1 (2:1 Multiplexer)
// ============================================================================

// Constructs a 2:1 MUX with 3 Input pins (D0, D1, SEL) and 1 Output pin (Y).
Mux2to1::Mux2to1(int row, int col) : Component("MUX", "MUX 2:1", row, col) {
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "MUX D0");
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "MUX D1");
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "MUX SEL");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "MUX Out Y");
}

// Evaluates MUX logic: routes D1 to Y if SEL is HIGH, otherwise routes D0 to Y.
void Mux2to1::evaluate() {
    updateHealthFromInputs();
    Pin* out = getPin(3);
    if (out == nullptr) return;

    if (isBurnedOut()) {
        out->setDigitalState(false);
        return;
    }

    bool d0  = getPin(0)->isHigh();
    bool d1  = getPin(1)->isHigh();
    bool sel = getPin(2)->isHigh();
    out->setDigitalState(sel ? d1 : d0);
}

// ============================================================================
// Demux1to2 (1:2 Demultiplexer)
// ============================================================================

// Constructs a 1:2 DEMUX with 2 Input pins (IN, SEL) and 2 Output pins (Y0, Y1).
Demux1to2::Demux1to2(int row, int col) : Component("DEMUX", "DEMUX 1:2", row, col) {
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "DEMUX IN");
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "DEMUX SEL");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "DEMUX Out Y0");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "DEMUX Out Y1");
}

// Evaluates DEMUX logic: routes IN to Y0 when SEL=0, or to Y1 when SEL=1.
void Demux1to2::evaluate() {
    updateHealthFromInputs();
    Pin* y0 = getPin(2);
    Pin* y1 = getPin(3);
    if (y0 == nullptr || y1 == nullptr) return;

    if (isBurnedOut()) {
        y0->setDigitalState(false);
        y1->setDigitalState(false);
        return;
    }

    bool in  = getPin(0)->isHigh();
    bool sel = getPin(1)->isHigh();
    y0->setDigitalState(!sel && in);
    y1->setDigitalState( sel && in);
}

// ============================================================================
// ShiftRegister4 (4-Bit SIPO Shift Register)
// ============================================================================

// Constructs a 4-bit Serial-In Parallel-Out Shift Register with DATA, CLK, RST inputs and Q0..Q3 outputs.
ShiftRegister4::ShiftRegister4(int row, int col)
    : Component("SHIFT_REG", "SHIFT 4b", row, col), prevClkHigh(false) {
    for (int i = 0; i < 4; ++i) bits[i] = false;

    addPin(Pin::Direction::Input,  Pin::Role::Signal, "SR DATA");
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "SR CLK");
    addPin(Pin::Direction::Input,  Pin::Role::Signal, "SR RST");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "SR Q0");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "SR Q1");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "SR Q2");
    addPin(Pin::Direction::Output, Pin::Role::Signal, "SR Q3");
}

// Returns the stored bit Q0..Q3 (index 0..3).
bool ShiftRegister4::getBit(int index) const {
    if (index < 0 || index >= 4) return false;
    return bits[index];
}

// Detects a rising edge on CLK (LOW -> HIGH) once per simulation step to shift DATA into Q0..Q3,
// or clears all 4 bits immediately when RST is HIGH.
void ShiftRegister4::latchClockEdge() {
    updateHealthFromInputs();
    if (isBurnedOut()) {
        for (int i = 0; i < 4; ++i) bits[i] = false;
        prevClkHigh = false;
        return;
    }

    bool data = getPin(0)->isHigh();
    bool clk  = getPin(1)->isHigh();
    bool rst  = getPin(2)->isHigh();

    if (rst) {
        for (int i = 0; i < 4; ++i) bits[i] = false;
    } else if (clk && !prevClkHigh) {
        // Rising edge: shift Q0 -> Q1 -> Q2 -> Q3 and load DATA into Q0
        bits[3] = bits[2];
        bits[2] = bits[1];
        bits[1] = bits[0];
        bits[0] = data;
    }
    prevClkHigh = clk;
}

// Drives output pins Q0..Q3 with the currently latched 4-bit register state (0V if burned out).
void ShiftRegister4::evaluate() {
    updateHealthFromInputs();
    for (int i = 0; i < 4; ++i) {
        Pin* q = getPin(static_cast<std::size_t>(3 + i));
        if (q != nullptr) {
            q->setDigitalState(!isBurnedOut() && bits[i]);
        }
    }
}

// ============================================================================
// SevenSegmentDisplay (4-Bit Hex/BCD to 7-Segment Display)
// ============================================================================

// Constructs a 7-Segment Display with 4 binary inputs (B3=8, B2=4, B1=2, B0=1).
SevenSegmentDisplay::SevenSegmentDisplay(int row, int col)
    : Component("SEVEN_SEG", "7-SEG", row, col), value(0) {
    for (int i = 0; i < 7; ++i) segments[i] = false;

    addPin(Pin::Direction::Input, Pin::Role::Signal, "7-Seg B3 (8)");
    addPin(Pin::Direction::Input, Pin::Role::Signal, "7-Seg B2 (4)");
    addPin(Pin::Direction::Input, Pin::Role::Signal, "7-Seg B1 (2)");
    addPin(Pin::Direction::Input, Pin::Role::Signal, "7-Seg B0 (1)");
}

// Returns the decoded 4-bit value (0..15).
int SevenSegmentDisplay::getValue() const { return value; }

// Returns true if segment `segIndex` (0=a, 1=b, 2=c, 3=d, 4=e, 5=f, 6=g) is lit.
bool SevenSegmentDisplay::isSegmentOn(int segIndex) const {
    if (segIndex < 0 || segIndex >= 7) return false;
    return segments[segIndex];
}

// Decodes the 4-bit binary input (0..F) into the 7 LED segments (a..g); turns all off if burned out.
void SevenSegmentDisplay::evaluate() {
    updateHealthFromInputs();
    if (isBurnedOut()) {
        value = 0;
        for (int i = 0; i < 7; ++i) segments[i] = false;
        return;
    }

    int b3 = getPin(0)->isHigh() ? 8 : 0;
    int b2 = getPin(1)->isHigh() ? 4 : 0;
    int b1 = getPin(2)->isHigh() ? 2 : 0;
    int b0 = getPin(3)->isHigh() ? 1 : 0;
    value = b3 + b2 + b1 + b0;

    // Standard 7-segment bitmask for 0..9 and A..F: {a, b, c, d, e, f, g}
    static const bool lut[16][7] = {
        {1, 1, 1, 1, 1, 1, 0}, // 0
        {0, 1, 1, 0, 0, 0, 0}, // 1
        {1, 1, 0, 1, 1, 0, 1}, // 2
        {1, 1, 1, 1, 0, 0, 1}, // 3
        {0, 1, 1, 0, 0, 1, 1}, // 4
        {1, 0, 1, 1, 0, 1, 1}, // 5
        {1, 0, 1, 1, 1, 1, 1}, // 6
        {1, 1, 1, 0, 0, 0, 0}, // 7
        {1, 1, 1, 1, 1, 1, 1}, // 8
        {1, 1, 1, 1, 0, 1, 1}, // 9
        {1, 1, 1, 0, 1, 1, 1}, // A
        {0, 0, 1, 1, 1, 1, 1}, // b
        {1, 0, 0, 1, 1, 1, 0}, // C
        {0, 1, 1, 1, 1, 0, 1}, // d
        {1, 0, 0, 1, 1, 1, 1}, // E
        {1, 0, 0, 0, 1, 1, 1}  // F
    };

    for (int i = 0; i < 7; ++i) {
        segments[i] = lut[value][i];
    }
}
