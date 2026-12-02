#include <cassert>
#include <iostream>
#include <string>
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

    // Generate truth table backwards from `probe` -> should discover btnA & btnB and compute XNOR!
    TruthTableData tt = TruthTableGenerator::generate(grid, probe);
    assert(tt.hasTable());
    assert(tt.inputLabels.size() == 2);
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

    std::cout << "[PASS] New gates/ICs/Clock/Probe, 5-color wire cycle, and backward-DFS Truth Table\n";
}

int main() {
    testPlacementAndGuardrails();
    testAdjustableSupplyAndWarnings();
    testDipICInSingleCell();
    testNewComponentsWireColorsAndTruthTable();
    std::cout << "All grid_sim tests passed!\n";
    return 0;
}
