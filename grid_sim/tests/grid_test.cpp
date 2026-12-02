#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include "grid_sim/model/AdvancedModules.hpp"
#include "grid_sim/model/CircuitGrid.hpp"
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/IODevices.hpp"
#include "grid_sim/model/TruthTable.hpp"

static void testPlacementAndGuardrails() {
    CircuitGrid grid;
    Component* btnA = grid.placeComponent(ComponentKind::PushButton, 0, 0);
    Component* btnB = grid.placeComponent(ComponentKind::PushButton, 1, 0);
    Component* andG = grid.placeComponent(ComponentKind::AndGate, 0, 2);
    Component* ledR = grid.placeComponent(ComponentKind::RedLED, 0, 4);

    assert(btnA != nullptr && btnB != nullptr && andG != nullptr && ledR != nullptr);
    // Occupied cell and out-of-bounds (>= 5) cells must reject placement
    assert(grid.placeComponent(ComponentKind::OrGate, 0, 0) == nullptr);
    assert(grid.placeComponent(ComponentKind::OrGate, 5, 0) == nullptr);
    assert(grid.placeComponent(ComponentKind::OrGate, 0, 5) == nullptr);

    std::string err;
    // Output -> Output must be blocked
    assert(grid.addWire(btnA->getPin(0), btnB->getPin(0), err) == nullptr);
    // Input -> Input must be blocked
    assert(grid.addWire(andG->getPin(0), ledR->getPin(0), err) == nullptr);

    // Valid connections (in both Output->Input and Input->Output click order)
    Wire* w1 = grid.addWire(btnA->getPin(0), andG->getPin(0), err);
    Wire* w2 = grid.addWire(andG->getPin(1), btnB->getPin(0), err);
    Wire* w3 = grid.addWire(andG->getPin(2), ledR->getPin(0), err);
    assert(w1 != nullptr && w2 != nullptr && w3 != nullptr);

    // Second wire to already-driven input must be blocked
    assert(grid.addWire(btnB->getPin(0), andG->getPin(0), err) == nullptr);

    LED* red = static_cast<LED*>(ledR);
    assert(red->isLit() == false);

    btnA->onClick();
    grid.simulate();
    assert(red->isLit() == false);

    btnB->onClick();
    grid.simulate();
    assert(red->isLit() == true);

    // Delete single wire -> LED turns OFF
    assert(grid.removeWire(w3) == true);
    assert(red->isLit() == false);

    // Delete component -> removes attached wires too
    assert(grid.removeComponent(andG) == true);
    assert(grid.getWires().empty());
    assert(grid.getComponentAt(0, 2) == nullptr);

    std::cout << "[PASS] Grid placement, wire guardrails, and Backspace delete logic\n";
}

static void testAdjustableSupplyAndWarnings() {
    CircuitGrid grid;
    Component* blueLedComp = grid.placeComponent(ComponentKind::BlueLED, 2, 3);
    LED* blueLed = static_cast<LED*>(blueLedComp);

    PowerSupply& ps = grid.getPowerSupply();
    std::string err;
    assert(grid.addWire(ps.getChannelPin(0), blueLed->getInputPin(), err) != nullptr);

    // CH1 = 1.5V (too low for Blue LED 3.0V threshold -> UnderVoltage warning)
    ps.setChannelEnabled(0, true);
    ps.setChannelVoltage(0, 1.5f);
    grid.simulate();
    assert(blueLed->isLit() == false);
    assert(blueLed->getHealth() == HealthStatus::UnderVoltage);
    assert(!grid.getWarnings().empty());

    // CH1 = 3.5V (healthy -> Blue LED lights up, no warnings)
    ps.setChannelVoltage(0, 3.5f);
    grid.simulate();
    assert(blueLed->isLit() == true);
    assert(blueLed->getHealth() == HealthStatus::Ok);
    assert(grid.getWarnings().empty());

    // CH1 = 6.5V (> 5.5V -> Burnout warning!)
    ps.setChannelVoltage(0, 6.5f);
    grid.simulate();
    assert(blueLed->isLit() == false);
    assert(blueLed->getHealth() == HealthStatus::BurnedOut);
    assert(!grid.getWarnings().empty());

    std::cout << "[PASS] 4-channel power supply thresholds & overvoltage burnout warnings\n";
}

static void testDipICInSingleCell() {
    CircuitGrid grid;
    Component* dipComp = grid.placeComponent(ComponentKind::IC7404, 3, 2);
    Component* ledComp = grid.placeComponent(ComponentKind::GreenLED, 3, 4);
    DipIC* ic7404 = static_cast<DipIC*>(dipComp);
    LED* grnLed = static_cast<LED*>(ledComp);

    PowerSupply& ps = grid.getPowerSupply();
    std::string err;

    // Wire 7404 Pin 2 (Gate 1 Out, index 1) -> Green LED
    assert(grid.addWire(ic7404->getPin(1), grnLed->getInputPin(), err) != nullptr);

    // Without VCC/GND, 7404 is unpowered -> LED OFF
    assert(ic7404->isPowered() == false);
    assert(grnLed->isLit() == false);

    // Wire Fixed 5V -> Pin 14 (index 13) and GND -> Pin 7 (index 6)
    assert(grid.addWire(ps.getChannelPin(PowerSupply::FIXED_5V_INDEX), ic7404->getPin(13), err) != nullptr);
    assert(grid.addWire(ps.getGndPin(), ic7404->getPin(6), err) != nullptr);

    // Powered! Pin 1 is 0V -> NOT(0) = 5V -> Green LED lights up!
    assert(ic7404->isPowered() == true);
    assert(grnLed->isLit() == true);

    std::cout << "[PASS] 14-pin DIP IC in 1 grid cell with VCC/GND power checks\n";
}

static void testNewComponentsWireColorsAndTruthTable() {
    CircuitGrid grid;
    Component* btnA  = grid.placeComponent(ComponentKind::PushButton, 0, 0);
    Component* btnB  = grid.placeComponent(ComponentKind::PushButton, 1, 0);
    Component* xorG  = grid.placeComponent(ComponentKind::XorGate,    0, 1);
    Component* notG  = grid.placeComponent(ComponentKind::NotGate,    0, 2);
    Component* probe = grid.placeComponent(ComponentKind::LogicProbe, 0, 3);
    Component* yel   = grid.placeComponent(ComponentKind::YellowLED,  1, 3);

    // Verify 5-color wire cycling (0, 1, 2, 3, 4)
    std::string err;
    Wire* w0 = grid.addWire(btnA->getPin(0), xorG->getPin(0), err);
    Wire* w1 = grid.addWire(btnB->getPin(0), xorG->getPin(1), err);
    Wire* w2 = grid.addWire(xorG->getPin(2), notG->getPin(0), err);
    Wire* w3 = grid.addWire(notG->getPin(1), probe->getPin(0), err);
    Wire* w4 = grid.addWire(notG->getPin(1), yel->getPin(0), err);
    assert(w0->getColorIndex() == 0);
    assert(w1->getColorIndex() == 1);
    assert(w2->getColorIndex() == 2);
    assert(w3->getColorIndex() == 3);
    assert(w4->getColorIndex() == 4);

    // Toggle btnA ON so live state is (1, 0) -> XOR=1 -> NOT=0
    btnA->onClick();
    grid.simulate();
    assert(static_cast<LogicProbe*>(probe)->isHigh() == false);

    // Verify Cell IDs (A1..E5)
    assert(btnA->getCellId() == "A1");
    assert(btnB->getCellId() == "B1");
    assert(probe->getCellId() == "A4");

    // Generate truth table backwards from `probe`'s input pin -> should discover A1 & B1 and compute XNOR!
    TruthTableData tt = TruthTableGenerator::generateForPin(grid, probe->getPin(0));
    assert(tt.hasTable());
    assert(tt.inputLabels.size() == 2);
    assert(tt.inputLabels[0] == "A1");
    assert(tt.inputLabels[1] == "B1");
    assert(tt.rows.size() == 4);
    assert(tt.activeRowIndex == 2); // (1, 0) is row index 2
    assert(tt.outputs[0] == true);  // 0 XNOR 0 = 1
    assert(tt.outputs[1] == false); // 0 XNOR 1 = 0
    assert(tt.outputs[2] == false); // 1 XNOR 0 = 0
    assert(tt.outputs[3] == true);  // 1 XNOR 1 = 1

    // Original live switch states must be preserved after truth table generation
    assert(static_cast<Switch*>(btnA)->isOn() == true);
    assert(static_cast<Switch*>(btnB)->isOn() == false);

    // Test 7400 NAND DIP IC & ClockSource tick
    Component* clkComp = grid.placeComponent(ComponentKind::Clock1Hz, 3, 0);
    ClockSource* clk = static_cast<ClockSource*>(clkComp);
    assert(clk->isOn() == false);
    assert(grid.tickClocks(0.6f) == true);
    assert(clk->isOn() == true);

    Component* ic7400 = grid.placeComponent(ComponentKind::IC7400, 3, 2);
    assert(ic7400 != nullptr && ic7400->getPinCount() == 14);
    Component* ic74266 = grid.placeComponent(ComponentKind::IC74266, 4, 2);
    assert(ic74266 != nullptr && ic74266->getPinCount() == 14);

    std::cout << "[PASS] New gates/ICs/Clock/Probe, 5-color wire cycle, and pin-level Truth Table\n";
}

static void testDipICNodeIsolationTruthTable() {
    CircuitGrid grid;
    // Place 4 buttons and ONE 7408 AND DIP IC in cell C3 (row 2, col 2)
    Component* a1 = grid.placeComponent(ComponentKind::PushButton, 0, 0); // A1
    Component* b1 = grid.placeComponent(ComponentKind::PushButton, 1, 0); // B1
    Component* d1 = grid.placeComponent(ComponentKind::PushButton, 3, 0); // D1
    Component* e1 = grid.placeComponent(ComponentKind::PushButton, 4, 0); // E1
    Component* ic = grid.placeComponent(ComponentKind::IC7408,     2, 2); // C3

    assert(ic->getCellId() == "C3");
    PowerSupply& ps = grid.getPowerSupply();
    std::string err;

    // Power the 7408 IC: Pin 14 = VCC, Pin 7 = GND
    assert(grid.addWire(ps.getChannelPin(PowerSupply::FIXED_5V_INDEX), ic->getPin(13), err) != nullptr);
    assert(grid.addWire(ps.getGndPin(), ic->getPin(6), err) != nullptr);

    // Wire Gate 1 (Pins 1,2 -> Pin 3) to A1 & B1
    assert(grid.addWire(a1->getPin(0), ic->getPin(0), err) != nullptr);
    assert(grid.addWire(b1->getPin(0), ic->getPin(1), err) != nullptr);

    // Wire Gate 2 (Pins 4,5 -> Pin 6) to D1 & E1
    assert(grid.addWire(d1->getPin(0), ic->getPin(3), err) != nullptr);
    assert(grid.addWire(e1->getPin(0), ic->getPin(4), err) != nullptr);

    // Truth table for ONLY Pin 3 (index 2) must contain ONLY {A1, B1} (4 rows, NOT whole chip!)
    TruthTableData ttGate1 = TruthTableGenerator::generateForPin(grid, ic->getPin(2));
    assert(ttGate1.hasTable());
    assert(ttGate1.inputLabels.size() == 2);
    assert(ttGate1.inputLabels[0] == "A1");
    assert(ttGate1.inputLabels[1] == "B1");
    assert(ttGate1.rows.size() == 4);
    assert(ttGate1.outputs[0] == false && ttGate1.outputs[1] == false &&
           ttGate1.outputs[2] == false && ttGate1.outputs[3] == true);

    // Truth table for ONLY Pin 6 (index 5) must contain ONLY {D1, E1} (4 rows, NOT whole chip!)
    TruthTableData ttGate2 = TruthTableGenerator::generateForPin(grid, ic->getPin(5));
    assert(ttGate2.hasTable());
    assert(ttGate2.inputLabels.size() == 2);
    assert(ttGate2.inputLabels[0] == "D1");
    assert(ttGate2.inputLabels[1] == "E1");
    assert(ttGate2.rows.size() == 4);
    assert(ttGate2.outputs[3] == true);

    std::cout << "[PASS] Pin-level Truth Table isolates single DIP IC gate node (excludes sibling gates)\n";

    // Verify overloaded operators (==, !=, <<) on Component, Pin, Wire, and TruthTableData
    assert(*a1 == *a1);
    assert(*a1 != *b1);
    assert(*grid.getWires()[0] == *grid.getWires()[0]);
    assert(*grid.getWires()[0] != *grid.getWires()[1]);

    std::ostringstream oss;
    oss << *ic << " | " << *ic->getPin(2) << "\n" << ttGate1;
    std::string printed = oss.str();
    assert(printed.find("[C3] 7408 AND") != std::string::npos);
    assert(printed.find("A1 B1 | OUT") != std::string::npos);
    std::cout << "[PASS] Operator overloading (==, !=, << on Component, Pin, Wire, TruthTableData)\n";
}

static void testMuxDemuxShiftRegAndSevenSeg() {
    CircuitGrid grid;
    std::string err;

    // 1. Test 2:1 MUX + 1:2 DEMUX
    Component* d0  = grid.placeComponent(ComponentKind::PushButton, 0, 0);
    Component* d1  = grid.placeComponent(ComponentKind::PushButton, 1, 0);
    Component* sel = grid.placeComponent(ComponentKind::PushButton, 2, 0);
    Component* mux = grid.placeComponent(ComponentKind::Mux2to1,    0, 1);
    Component* dmx = grid.placeComponent(ComponentKind::Demux1to2,  0, 2);

    assert(grid.addWire(d0->getPin(0),  mux->getPin(0), err) != nullptr);
    assert(grid.addWire(d1->getPin(0),  mux->getPin(1), err) != nullptr);
    assert(grid.addWire(sel->getPin(0), mux->getPin(2), err) != nullptr);
    assert(grid.addWire(mux->getPin(3), dmx->getPin(0), err) != nullptr);
    assert(grid.addWire(sel->getPin(0), dmx->getPin(1), err) != nullptr);

    // D0=1, D1=0, SEL=0 -> MUX=1 -> DEMUX Y0=1, Y1=0
    d0->onClick();
    grid.simulate();
    assert(mux->getPin(3)->isHigh() == true);
    assert(dmx->getPin(2)->isHigh() == true);
    assert(dmx->getPin(3)->isHigh() == false);

    // SEL=1 -> MUX=D1=0 -> DEMUX Y0=0, Y1=0; then D1=1 -> MUX=1 -> DEMUX Y0=0, Y1=1
    sel->onClick();
    d1->onClick();
    grid.simulate();
    assert(mux->getPin(3)->isHigh() == true);
    assert(dmx->getPin(2)->isHigh() == false);
    assert(dmx->getPin(3)->isHigh() == true);

    // 2. Test 4-bit Shift Register -> 7-Segment Display
    Component* srData = grid.placeComponent(ComponentKind::PushButton,     3, 0);
    Component* srClk  = grid.placeComponent(ComponentKind::PushButton,     4, 0);
    Component* sr     = grid.placeComponent(ComponentKind::ShiftRegister4, 3, 2);
    Component* seg    = grid.placeComponent(ComponentKind::SevenSegment,   3, 4);

    assert(grid.addWire(srData->getPin(0), sr->getPin(0), err) != nullptr);
    assert(grid.addWire(srClk->getPin(0),  sr->getPin(1), err) != nullptr);
    // Wire Q3..Q0 -> B3..B0
    assert(grid.addWire(sr->getPin(6), seg->getPin(0), err) != nullptr); // Q3 -> B3 (8)
    assert(grid.addWire(sr->getPin(5), seg->getPin(1), err) != nullptr); // Q2 -> B2 (4)
    assert(grid.addWire(sr->getPin(4), seg->getPin(2), err) != nullptr); // Q1 -> B1 (2)
    assert(grid.addWire(sr->getPin(3), seg->getPin(3), err) != nullptr); // Q0 -> B0 (1)

    // Shift in bit '1': set DATA=1, pulse CLK HIGH then LOW -> Q0=1 -> 7-seg displays 1
    srData->onClick();
    srClk->onClick(); // rising edge!
    grid.simulate();
    srClk->onClick(); // falling edge
    grid.simulate();

    SevenSegmentDisplay* disp = static_cast<SevenSegmentDisplay*>(seg);
    assert(disp->getValue() == 1);
    assert(disp->isSegmentOn(1) == true && disp->isSegmentOn(2) == true && disp->isSegmentOn(0) == false);

    // Shift in bit '0': DATA=0, pulse CLK -> bits become 0010 -> 7-seg displays 2
    srData->onClick(); // DATA=0
    srClk->onClick();  // rising edge
    grid.simulate();
    assert(disp->getValue() == 2);

    std::cout << "[PASS] MUX 2:1, DEMUX 1:2, 4-bit Shift Register, and 7-Segment Display\n";
}

int main() {
    testPlacementAndGuardrails();
    testAdjustableSupplyAndWarnings();
    testDipICInSingleCell();
    testNewComponentsWireColorsAndTruthTable();
    testDipICNodeIsolationTruthTable();
    testMuxDemuxShiftRegAndSevenSeg();
    std::cout << "All grid_sim tests passed!\n";
    return 0;
}
