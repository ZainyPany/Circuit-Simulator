# Digital Logic Circuit Simulator — 5×5 Grid Edition (`grid_sim/`)
### Complete Viva Q&A Guide, Feature Architecture & Function Reference

> **Tip for your Demo / Viva:** Every function across `grid_sim/model/*.cpp`, `grid_sim/ui/*.cpp`, and `grid_sim/main.cpp` also has a 1–2 line comment directly above it explaining what it does, so if your instructor points at any function on screen, you can read its exact purpose immediately.

---

## Table of Contents
1. [Build, Run & Test Commands](#1-build-run--test-commands)
2. [UML Class Diagram (draw.io)](#2-uml-class-diagram-drawio)
3. [Where Core OOP Concepts Are Applied (Viva Reference)](#3-where-core-oop-concepts-are-applied-viva-reference)
4. [Instructor Viva Q&A — Feature-by-Feature ("Where & How")](#4-instructor-viva-qa--feature-by-feature-where--how)
5. [SOLID Principles Cheat Sheet](#5-solid-principles-cheat-sheet)
6. [Complete File-by-File & Function-by-Function Reference](#6-complete-file-by-file--function-by-function-reference)

---

## 1. Build, Run & Test Commands

Run from the root `Circuit-Simulator/` folder in **PowerShell** (close any open `grid_sim.exe` window before recompiling):

### Build & Launch GUI
```powershell
g++ -std=c++17 -Wall -Wextra -I. grid_sim/main.cpp grid_sim/model/Pin.cpp grid_sim/model/Component.cpp grid_sim/model/Wire.cpp grid_sim/model/LogicGate.cpp grid_sim/model/Gates.cpp grid_sim/model/IODevices.cpp grid_sim/model/DipIC.cpp grid_sim/model/AdvancedModules.cpp grid_sim/model/PowerSupply.cpp grid_sim/model/ComponentFactory.cpp grid_sim/model/CircuitGrid.cpp grid_sim/model/TruthTable.cpp grid_sim/ui/DrawHelpers.cpp grid_sim/ui/SideMenu.cpp grid_sim/ui/PowerSupplyPanel.cpp grid_sim/ui/GridRenderer.cpp grid_sim/ui/SimulatorApp.cpp -lsfml-graphics -lsfml-window -lsfml-system -o grid_sim/grid_sim.exe; .\grid_sim\grid_sim.exe
```

### Run Headless Unit Tests (Pure C++17 — No SFML)
```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic -I. grid_sim/tests/grid_test.cpp grid_sim/model/Pin.cpp grid_sim/model/Component.cpp grid_sim/model/Wire.cpp grid_sim/model/LogicGate.cpp grid_sim/model/Gates.cpp grid_sim/model/IODevices.cpp grid_sim/model/DipIC.cpp grid_sim/model/AdvancedModules.cpp grid_sim/model/PowerSupply.cpp grid_sim/model/ComponentFactory.cpp grid_sim/model/CircuitGrid.cpp grid_sim/model/TruthTable.cpp -o grid_sim/grid_test.exe; .\grid_sim\grid_test.exe
```

---

## 2. UML Class Diagram (`draw.io`)

A full, editable **draw.io** UML Class Diagram is saved at **`grid_sim/class_diagram.drawio`**.
- **How to open it:** Go to [app.diagrams.net](https://app.diagrams.net) → **Open Existing Diagram** → select `grid_sim/class_diagram.drawio` (or open directly inside VS Code with the *Draw.io Integration* extension).
- It separates the **Model Layer** (pure C++17) from the **UI Layer** (SFML 3.0) and explicitly draws **Inheritance (`──▷`)**, **Composition (`◆──>`)**, **Aggregation (`◇──>`)**, and **Dependency (`- - >`)** arrows.

---

## 3. Where Core OOP Concepts Are Applied (Viva Reference)

### 1. Inheritance (`IS-A` Hierarchy)
Shared state (`id`, `label`, `gridRow`, `gridCol`, `pins`, `health`) and helpers (`getCellId()`, `updateHealthFromInputs()`) are defined once in base classes and inherited down a multi-level hierarchy:
- **Level 1 → Level 2 (from `Component` in `model/Component.hpp`):**
  - `LogicGate : public Component` (`model/LogicGate.hpp`)
  - `DipIC : public Component` (`model/DipIC.hpp`)
  - `IONode : public Component` (`model/IODevices.hpp`)
  - `Mux2to1`, `Demux1to2`, `ShiftRegister4`, `SevenSegmentDisplay` (`model/AdvancedModules.hpp`)
- **Level 2 → Level 3 (from `LogicGate` in `model/Gates.hpp`):**
  - `AndGate`, `OrGate`, `NotGate`, `NandGate`, `NorGate`, `XorGate`, `XnorGate`
- **Level 2 → Level 3 → Level 4 (from `IONode` in `model/IODevices.hpp`):**
  - `Switch : public IONode`, `LED : public IONode`, `LogicProbe : public IONode`
  - `PushButton : public Switch` and `ClockSource : public Switch` (reuse `Switch`'s output pin & `evaluate()`, customizing click/timer behavior).

### 2. Polymorphism (Runtime Dynamic Dispatch via `virtual` / `override`)
High-level code operates purely on base `Component*` and `LogicGate*` pointers—C++ automatically invokes the right subclass implementation at runtime:
- **`Component::evaluate() = 0`** (`model/Component.hpp`): Overridden by `LogicGate`, `DipIC`, `Switch`, `LED`, and `LogicProbe`. Inside `CircuitGrid::simulate()` (`model/CircuitGrid.cpp`), one single loop calls `components[i]->evaluate()` without any `if/else` checking component types.
- **`LogicGate::computeOutput(inputs) = 0`** (`model/LogicGate.hpp`): Overridden by all 7 concrete gates (`AndGate`..`XnorGate`). Both standalone gates on the grid AND internal gates inside `DipIC` dispatch polymorphically through `LogicGate::evaluate()`.
- **`Component::onClick()`** (`model/Component.hpp`): Virtual hook overridden by `Switch::onClick()` (toggles ON/OFF) and `ClockSource::onClick()` (pauses/resumes clock). `SimulatorApp::handleLeftClick()` simply calls `existing->onClick()`.
- **Factory Return Type:** `ComponentFactory::create()` (`model/ComponentFactory.cpp`) returns `std::unique_ptr<Component>` pointing to any concrete subclass.

### 3. Operator Overloading
Custom operators make domain objects expressive, comparable, and printable to standard streams:
- **`Component::operator==` and `Component::operator!=`** (`model/Component.hpp`, `model/Component.cpp`): Compares two components for identity using their unique auto-generated `id`.
- **`Component::operator=` (Move Assignment)** (`model/Component.hpp`, `model/Component.cpp`): Safely transfers `std::unique_ptr<Pin>` ownership and updates every `Pin::owner` back-pointer.
- **`Wire::operator==` and `Wire::operator!=`** (`model/Wire.hpp`, `model/Wire.cpp`): Checks whether two `Wire` objects connect the exact same `(sourcePin -> destinationPin)` pair.
- **`operator<<` (Stream Insertion — `friend`)**:
  - `Pin` (`model/Pin.cpp`): `std::cout << pin` prints `"AND Out Y: 5.0V [HIGH]"`.
  - `Component` (`model/Component.cpp`): `std::cout << comp` prints `"[C3] 7408 AND (ID #5)"`.
  - `TruthTableData` (`model/TruthTable.cpp`): `std::cout << tt` pretty-prints the full ASCII truth table with Cell ID headers and all $2^N$ rows.

### 4. Composition (`OWNS` — Strong Ownership, Tied Lifetimes)
When the parent object is destroyed, all composed child objects are automatically destroyed too (implemented via value members and `std::unique_ptr`):
- **`Component` owns `std::vector<std::unique_ptr<Pin>> pins`** (`model/Component.hpp`): Pins cannot exist without their owning component.
- **`DipIC` owns `std::vector<std::unique_ptr<LogicGate>> internalGates`** (`model/DipIC.hpp`): Each 14-pin DIP IC composes 4 or 6 internal `LogicGate` instances.
- **`CircuitGrid` owns `components`, `wires`, and `PowerSupply`** (`model/CircuitGrid.hpp`): Deleting `CircuitGrid` (or calling `clearAll()`) destroys every component and wire on the board.
- **`PowerSupply` owns `channels` (each owning `unique_ptr<Pin> outputPin`) and `unique_ptr<Pin> gndPin`** (`model/PowerSupply.hpp`).
- **`SimulatorApp` owns `CircuitGrid`, `SideMenu`, `PowerSupplyPanel`, and `GridRenderer`** (`ui/SimulatorApp.hpp`).

### 5. Aggregation (`USES / POINTS TO` — Weak Non-Owning Reference, Independent Lifetimes)
Objects hold raw pointers to objects owned elsewhere; destroying the holder never destroys the referenced parts:
- **`Wire` aggregates `Pin* sourcePin` and `Pin* destinationPin`** (`model/Wire.hpp`): The pins are owned by their `Component`s (or `PowerSupply`). When you select a wire and press `Backspace` to delete it, the pins on the ICs, buttons, and LEDs continue to exist untouched!
- **`CircuitGrid::cells[5][5]`** (`model/CircuitGrid.hpp`): Holds non-owning `Component*` pointers for $O(1)$ grid lookup, while `std::vector<std::unique_ptr<Component>> components` owns their memory.
- **`SimulatorApp` selection pointers** (`Component* selectedComponent`, `Pin* selectedNodePin`, `Wire* selectedWire`, `Pin* wiringStartPin` in `ui/SimulatorApp.hpp`): Non-owning observer pointers into `CircuitGrid`.

---

## 4. Instructor Viva Q&A — Feature-by-Feature ("Where & How")

### Q1: "Where do you declare and create new components, and how does click-to-place work?"
- **Where components are declared:**
  - Base class: `grid_sim/model/Component.hpp` (`class Component`)
  - Single logic gates: `grid_sim/model/LogicGate.hpp` & `grid_sim/model/Gates.hpp` (`AndGate`, `OrGate`, `NotGate`, `XorGate`, `NorGate`)
  - Inputs & Outputs: `grid_sim/model/IODevices.hpp` (`IONode`, `Switch`, `PushButton`, `LED`)
  - 14-pin DIP ICs: `grid_sim/model/DipIC.hpp` (`DipIC`: `7408`, `7432`, `7404`, `7486`, `7402`)
- **Where new component objects are created:**
  - `ComponentFactory::create(ComponentKind kind, int row, int col)` in `grid_sim/model/ComponentFactory.cpp`! It returns a `std::unique_ptr<Component>`. All `new` calls live in this single factory (Dependency Inversion & Open/Closed principles).
- **How click-to-place works step by step:**
  1. User clicks an item in the left palette → `SideMenu::handleClick()` (`ui/SideMenu.cpp`) saves `selectedKind` and sets `hasSelection = true`.
  2. User clicks an empty cell in the 5×5 grid → `SimulatorApp::handleLeftClick()` (`ui/SimulatorApp.cpp`) calls `GridRenderer::cellAt()` to convert pixel `(x, y)` into `(row, col)`.
  3. If `grid.getComponentAt(row, col) == nullptr`, it calls `CircuitGrid::placeComponent(kind, row, col)` (`model/CircuitGrid.cpp`), which calls `ComponentFactory::create()`, stores the pointer in `cells[row][col]` and ownership in `components`, then calls `simulate()`.

---

### Q2: "Where and how did you implement the neat corridor wire routing logic?"
- **Where:** `grid_sim/ui/GridRenderer.cpp`
- **Functions involved:**
  - `GridRenderer::cellRect(row, col)` — places each `122 × 104` cell separated by `24 px` horizontal and vertical gaps (`gapX`, `gapY`).
  - `GridRenderer::verticalCorridorX(index)` & `horizontalCorridorY(index)` — compute the exact center line of the 6 vertical gaps (`0..5`) and 6 horizontal gaps (`0..5`, including the outer border corridors).
  - `GridRenderer::resolvePinPort(pin, grid, supplyPanel, outPort)` — figures out which adjacent corridor a pin should step straight out into:
    - Left-edge input pins step left into vertical corridor `col`.
    - Right-edge output pins step right into vertical corridor `col + 1`.
    - Power Supply pins step left into vertical corridor `5` (right perimeter).
    - Top-edge DIP IC pins (14..8) step up into horizontal corridor `row`; bottom-edge DIP IC pins (1..7) step down into horizontal corridor `row + 1`.
  - `GridRenderer::computeWirePath(wire, wireIndex, grid, supplyPanel)` — builds the 90-degree polyline strictly along those corridor lines so **no wire ever cuts across a component cell**:
    - Adds a 5-lane offset `lane = ((wireIndex % 5) - 2) * 3.5f` (`-7, -3.5, 0, +3.5, +7 px`) inside the `24 px` gap so parallel wires don't overlap.
    - Vertical-to-Vertical in different columns routes through `closestHorizontalCorridor(...)`; Horizontal-to-Horizontal in different rows routes through `closestVerticalCorridor(...)`; Vertical-to-Horizontal meets at one clean 90° corner.
  - `GridRenderer::drawPolyline(...)` — draws each thick segment plus rounded circular corner caps at every bend.

---

### Q3: "How does click-to-wire work, and where are the safety guardrails?"
- **No drag logic needed:** `SimulatorApp::handlePinClick(Pin* pin)` (`ui/SimulatorApp.cpp`):
  - **First pin click:** stores `wiringStartPin = pin` (which draws a yellow ring around it).
  - **Second pin click:** calls `CircuitGrid::addWire(wiringStartPin, pin, err)` and resets `wiringStartPin = nullptr`.
- **Where the guardrails live:**
  1. `Wire::canConnect(a, b, reasonOut)` (`model/Wire.cpp`) checks and blocks:
     - `a == b` (connecting a pin to itself)
     - `Output → Output` (short circuit)
     - `Input → Input` (no driver)
     - `outPin->getOwner() == inPin->getOwner()` (shorting a component back into itself)
     - `+V → GND`, `GND → VCC`, or `Signal → VCC/GND`
  2. `CircuitGrid::inputAlreadyDriven(inPin)` (`model/CircuitGrid.cpp`) blocks connecting a **second wire** into an input pin that already has a driver.
  3. If blocked, `err` is displayed in red under **ACTION / GUARDRAIL** in `SimulatorApp::drawStatusAndWarnings()`.

---

### Q4: "How do you select and delete components or wires using Backspace without crashing (dangling pointers)?"
- **Selecting a wire:**
  - On `MouseMoved`, `SimulatorApp::run()` calls `GridRenderer::wireAt(pos, ...)` to update `hoveredWire` (shows light-blue hover halo).
  - `GridRenderer::wireAt()` runs `computeWirePath()` for each wire and calls `pointToSegmentDistance()` (`ui/DrawHelpers.cpp`) against every segment of the routed polyline (within `8 px`).
  - On Left-click in a gap (`!insideCell`), `SimulatorApp::handleLeftClick()` sets `selectedWire = w` (highlights the wire in gold).
- **Selecting a component:**
  - Clicking an occupied cell in `SimulatorApp::handleLeftClick()` sets `selectedComponent = existing` (cyan cell highlight) and calls `existing->onClick()` (toggles PushButton/Switch).
- **Deleting on Backspace:**
  - `SimulatorApp::handleBackspaceDelete()` checks `selectedWire` first (`grid.removeWire(selectedWire)`), else `selectedComponent` (`grid.removeComponent(selectedComponent)`).
  - **Dangling-pointer protection:** Inside `CircuitGrid::removeComponent(comp)` (`model/CircuitGrid.cpp`), before erasing the component, it loops through `wires` and **deletes every wire whose source or destination pin is owned by `comp`**, clears `cells[row][col] = nullptr`, and re-simulates!

---

### Q5: "How does the 4-Channel Bench Power Supply work?"
- **Model:** `grid_sim/model/PowerSupply.hpp` & `.cpp`
  - Owns 4 `PowerChannel` entries: `CH1` (3.3V), `CH2` (5.0V), `CH3` (0.0V) — all adjustable `0.0V–9.0V` in `0.5V` steps — plus `5V FIX` (fixed `5.0V`, `adjustable = false`) and a shared `gndPin` (`Role::Gnd`).
  - `PowerSupply::adjustVoltage()`, `toggleChannel()`, and `updatePins()` update each channel's output `Pin` voltage (or `0V` when OFF).
  - `PowerSupply::getFixed5VOutput()` feeds the board's `Switch` and `PushButton` components during `CircuitGrid::simulate()`.
- **UI:** `grid_sim/ui/PowerSupplyPanel.hpp` & `.cpp`
  - `buildLayout()` computes rectangles for `[-]`, `[+]`, `ON/OFF`, and left-edge terminal pin positions.
  - `handleClick()` calls `supply.adjustVoltage()` / `supply.toggleChannel()`; `findPinAt()` lets you wire any channel or `GND` directly into the grid.

---

### Q6: "How do voltage thresholds, under-voltage, and >5.5V burnout warnings work?"
- **Thresholds (`VoltageRules` in `model/Pin.hpp`):**
  - `<= 0.8V`: TTL LOW (`Pin::isLow()`)
  - `0.8V – 2.0V`: Undefined / weak TTL signal (`Pin::isUndefined()`)
  - `2.0V – 5.5V`: TTL HIGH (`Pin::isHigh()`)
  - `> 5.5V`: Overvoltage Burnout (`Pin::isOvervoltage()`)
- **Detection:**
  - `Component::updateHealthFromInputs()` (`model/Component.cpp`) inspects all input pins of Gates and DIP ICs and sets `health = BurnedOut` or `UnderVoltage` + fills `warningMessage`. Burned-out gates/ICs output `0V`.
  - `LED::evaluate()` (`model/IODevices.cpp`) checks color-specific turn-on voltages (**Red `1.8V`**, **Green `2.2V`**, **Blue `3.0V`**) and sets `BurnedOut` if `> 5.5V` or `UnderVoltage` if driven below its turn-on voltage.
- **Display:**
  - `CircuitGrid::simulate()` gathers every non-empty `warningMessage` into `warnings`.
  - `GridRenderer::drawComponent()` draws a red border + `"BURNED!"` badge (or amber border for under-voltage).
  - `SimulatorApp::drawStatusAndWarnings()` prints all active warnings in the bottom-right **STATUS & WARNINGS** panel.

---

### Q7: "How does a 14-pin DIP IC work inside a single grid cell?"
- **Model (`model/DipIC.cpp`):**
  - `DipIC` inherits from `Component` (so it drops into any `5×5` cell identically to an LED or single gate).
  - `DipIC::buildInternalStructure()` composes real `AndGate`/`OrGate`/`NotGate`/`XorGate`/`NorGate` objects (`std::vector<std::unique_ptr<LogicGate>> internalGates`) mapped to authentic 74xx datasheet pinouts (`7408`, `7432`, `7404`, `7486`, `7402`), with Pin 14 = `Role::Vcc` and Pin 7 = `Role::Gnd`.
  - `DipIC::evaluate()` checks `hasVcc` (Pin 14 `2.0V–5.5V`) and `hasGnd` (Pin 7 connected to `GND`). If unpowered or burned out, outputs stay `0V`; if powered, it evaluates each internal `LogicGate`.
- **Rendering (`ui/GridRenderer.cpp`):**
  - `pinScreenPosition()` places Pins `1..7` evenly across the bottom edge and Pins `14..8` across the top edge of the `122 × 104` cell, with red `V` (Pin 14), blue `G` (Pin 7), pin numbers, and a live green/red power status LED dot.

---

### Q8: "How does the simulation propagate signals through chained components?"
- **Where:** `CircuitGrid::simulate()` (`model/CircuitGrid.cpp`)
- **How:**
  1. Updates `powerSupply.updatePins()` and passes `fixed5V` to all `Switch`/`PushButton` components.
  2. Calls `pin->resetInput()` on every input pin so disconnected pins never hold stale voltages.
  3. Runs **12 iterative passes** of: evaluate all `components[i]->evaluate()` → propagate all `wires[w]->propagate()`. This resolves arbitrary chains like `PowerSupply → Switch → 7408 → 7404 → LED` without needing topological sorting and safely stops if a user creates a feedback loop.
  4. Runs a final `evaluate()` pass and collects all active warnings.

### Q9: "How do visible Cell IDs, 5 cycling wire colors, and the explicit Node-Level Truth Table work?"
- **Unique Visible Cell IDs (`A1`–`E5`):**
  - `Component::makeCellId(row, col)` and `Component::getCellId()` (`model/Component.cpp`) assign every cell a unique ID (`A1`..`E5`), displayed as a badge on every placed cell in `GridRenderer::drawComponent()` and used in warnings, status text, and Truth Table input headers.
- **5 Distinct Cycling Wire Colors:**
  - `CircuitGrid::nextWireColorIndex` cycles `0 → 1 → 2 → 3 → 4 → 0` each time `CircuitGrid::addWire()` creates a wire, storing `colorIndex` inside `Wire`.
  - `GridRenderer::draw()` maps `colorIndex` to 5 distinct colors (**Cyan, Orange, Magenta, Lime Green, Yellow**), drawn bright & thick (`4.0 px`) when HIGH and dimmed (`55%`) when LOW, or **Red** when `> 5.5V` overvoltage.
- **Explicit Pin-Level Truth Table via Backward DFS (`grid_sim/model/TruthTable.cpp`):**
  - Click a specific **Pin** (highlighted in **cyan**—e.g., Pin 3 of a `7408` DIP IC, or click an LED/Gate/Probe to select its primary pin), then click the **"Generate Truth Table"** button in the bottom-right panel (`SimulatorApp::handleGenerateTruthTable()`).
  - **Pin-Level Backward DFS (`TruthTableGenerator::generateForPin`):** Traces backward **pin-by-pin** from ONLY the selected pin. When hitting a 14-pin `DipIC` output pin, `DipIC::getUpstreamInputPinsFor(pin)` returns **only that single internal gate's input pin(s)**—never mixing in other gates on the same chip!
  - **Simulation Sweep:** Labels columns by each leaf input's unique Cell ID (`A1`, `B1`, ...), tests all $2^N$ combinations (up to 4 inputs = 16 rows), restores live switch states, and highlights the live active row in green via `TruthTableGenerator::updateActiveRow()`.

---

## 5. SOLID Principles Cheat Sheet

| Principle | Exact Location in `grid_sim/` | Why It Matters |
|---|---|---|
| **S — Single Responsibility** | `model/` (zero SFML) vs. `ui/` (SFML only) | Simulation logic is unit-tested headlessly (`grid_test.cpp`); rendering never calculates truth tables. |
| **O — Open/Closed** | `LogicGate` + `Gates.cpp` + `ComponentFactory` | Adding a new gate (e.g., `NandGate`) requires adding 1 subclass + 1 `switch` case—`CircuitGrid`, `Wire`, and `GridRenderer` don't change. |
| **L — Liskov Substitution** | `Component*` used everywhere in `CircuitGrid` | `DipIC`, `AndGate`, `PushButton`, and `LED` all substitute cleanly as `Component*` in the 5×5 grid. |
| **I — Interface Segregation** | `model/` classes have no SFML `draw()` methods | Model classes aren't forced to depend on `sf::RenderWindow` or `sf::Font`. |
| **D — Dependency Inversion** | `CircuitGrid` depends on `Component` + `ComponentFactory` | High-level grid/wiring logic depends on abstractions (`Component`, `Pin`), not concrete gates. |

---

## 6. Complete File-by-File & Function-by-Function Reference

### `grid_sim/main.cpp`
| Function | What It Does |
|---|---|
| `main()` | Instantiates `SimulatorApp` and calls `app.run()`. |

### `grid_sim/model/Pin.cpp`
| Function | What It Does |
|---|---|
| `Pin::Pin(...)` | Initializes direction (`Input`/`Output`), role (`Signal`/`Vcc`/`Gnd`), label, and owner pointer. |
| `getDirection()` / `getRole()` | Returns pin direction / electrical role. |
| `getVoltage()` / `setVoltage(v)` | Reads or sets analog voltage (clamps `< 0V` to `0V`). |
| `isDriven()` / `setDriven(val)` | Tracks whether an active driver is connected. |
| `isConnectedToGnd()` / `setConnectedToGnd(val)` | Tracks valid connection to an active GND terminal. |
| `isHigh()` / `isLow()` / `isUndefined()` / `isOvervoltage()` | Evaluates TTL voltage thresholds (`>=2.0V`, `<=0.8V`, `0.8V–2.0V`, `>5.5V`). |
| `setDigitalState(high)` | Drives pin to `5.0V` (true) or `0.0V` (false) with `driven = true`. |
| `resetInput()` | Resets an input pin to `0V`, undriven, ungrounded before each simulation step. |
| `getLabel()` / `getOwner()` / `setOwner(comp)` | Accesses tooltip label and owning `Component*`. |

### `grid_sim/model/Component.cpp`
| Function | What It Does |
|---|---|
| `formatVolts(v)` *(static helper)* | Formats a voltage float to 1 decimal place (`"6.5V"`). |
| `Component::Component(...)` | Assigns auto-incrementing ID, device type, label, and `(row, col)`. |
| `Component::~Component()` | Virtual destructor for safe polymorphic cleanup. |
| `Component(Component&&)` / `operator=(Component&&)` | Move semantics transferring owned `pins` and updating every `Pin::owner` to `this`. |
| `addPin(dir, role, label)` | Creates and owns a new `Pin` bound to this component (Composition). |
| `updateHealthFromInputs()` | Scans all input pins for `>5.5V` (BurnedOut) or `0.8V–2.0V` (UnderVoltage) and sets `warningMessage`. |
| `getId()` / `getLabel()` / `getDeviceType()` | Returns unique ID, short label, and type tag. |
| `getRow()` / `getCol()` / `setGridCell(r, c)` | Gets/sets grid coordinates (`0..4`). |
| `getHealth()` / `getWarningMessage()` / `isBurnedOut()` | Reports component health status and warning text. |
| `getInputPins()` / `getOutputPins()` / `getPin(i)` / `getPinCount()` | Accessors for owned pins. |
| `onClick()` | Virtual click hook (no-op by default; overridden by `Switch`). |

### `grid_sim/model/Wire.cpp`
| Function | What It Does |
|---|---|
| `Wire::Wire(src, dst)` | Validates guardrails via `canConnect()` and normalizes `sourcePin = Output`, `destinationPin = Input`. |
| `Wire::canConnect(a, b, reasonOut)` | Enforces all wiring safety guardrails (blocks Output→Output, Input→Input, self-shorts, power shorts). |
| `Wire::propagate()` | Copies source voltage (or GND connectivity) to destination pin. |
| `getSource()` / `getDestination()` | Returns non-owning `Pin*` endpoints (Aggregation). |
| `getVoltage()` / `isHigh()` / `isOvervoltage()` | Reports live electrical state on the wire. |

### `grid_sim/model/LogicGate.cpp` & `Gates.cpp`
| Function | What It Does |
|---|---|
| `LogicGate::LogicGate(...)` | Creates `inputCount` Input pins (`A`, `B`, ...) and 1 Output pin (`Y`). |
| `LogicGate::evaluate()` | Checks input health, converts inputs via `isHigh()`, calls `computeOutput()`, drives output (`0V` if burned out). |
| `LogicGate::getOutputPin()` | Returns the gate's single Output pin. |
| `AndGate::computeOutput()` | Returns `true` iff all inputs are `true`. |
| `OrGate::computeOutput()` | Returns `true` if any input is `true`. |
| `NotGate::computeOutput()` | Inverts its single input (`!inputs[0]`). |
| `XorGate::computeOutput()` | Returns `true` for odd parity (`A != B`). |
| `NorGate::computeOutput()` | Returns `true` iff all inputs are `false`. |

### `grid_sim/model/IODevices.cpp`
| Function | What It Does |
|---|---|
| `IONode::IONode(...)` / `~IONode()` | Base constructor/destructor for I/O devices. |
| `Switch::Switch(...)` | Creates 1 Output pin, initially OFF (`0V`). |
| `Switch::isOn()` / `setOn()` / `setSupplyVoltage(v)` | State and supply-rail getters/setters. |
| `Switch::onClick()` | Toggles switch/button ON ↔ OFF when clicked on the grid. |
| `Switch::evaluate()` | Drives output pin to `supplyVoltage` (5V) if ON, else `0V`. |
| `Switch::getOutputPin()` | Returns the switch's Output pin. |
| `PushButton::PushButton(r, c)` | Tactile button subclass of `Switch` labeled `"BTN"`. |
| `LED::LED(color, r, c)` | Creates 1 Input pin and sets realistic forward turn-on voltage (`Red 1.8V`, `Green 2.2V`, `Blue 3.0V`). |
| `LED::getColor()` / `isLit()` / `getForwardVoltage()` / `getInputPin()` | LED property accessors. |
| `LED::evaluate()` | Sets `BurnedOut` if `>5.5V`, `UnderVoltage` if too weak, or lights up if `voltage >= forwardVoltage`. |

### `grid_sim/model/DipIC.cpp`
| Function | What It Does |
|---|---|
| `dipLabel(t)` *(static helper)* | Maps `DipICType` to `"7408 AND"`, `"7432 OR"`, `"7404 NOT"`, `"7486 XOR"`, or `"7402 NOR"`. |
| `DipIC::DipIC(type, r, c)` | Initializes 14-pin DIP IC and calls `buildInternalStructure()`. |
| `DipIC::buildInternalStructure()` | Composes internal `LogicGate`s with authentic 74xx datasheet pinouts and creates all 14 pins (`Pin 14=VCC`, `Pin 7=GND`). |
| `DipIC::getICType()` / `isPowered()` | Returns chip model and live VCC+GND powered flag. |
| `DipIC::evaluate()` | Checks health + Pin 14 VCC + Pin 7 GND; if powered, evaluates internal gates and drives IC output pins. |

### `grid_sim/model/AdvancedModules.cpp`
| Function | What It Does |
|---|---|
| `Mux2to1::evaluate()` | 2:1 Multiplexer: routes `D1` to `Y` when `SEL=1`, else `D0`. |
| `Demux1to2::evaluate()` | 1:2 Demultiplexer: routes `IN` to `Y0` (`SEL=0`) or `Y1` (`SEL=1`). |
| `ShiftRegister4::latchClockEdge()` / `evaluate()` | 4-bit SIPO Shift Register: shifts `DATA` into `Q0..Q3` on rising `CLK` edge (clears on `RST=1`), called once per simulation step. |
| `SevenSegmentDisplay::evaluate()` | Decodes 4-bit binary input (`B3..B0`, `0..F`) into 7 glowing red LED segments (`a..g`). |

### `grid_sim/model/PowerSupply.cpp`
| Function | What It Does |
|---|---|
| `PowerSupply::PowerSupply()` | Creates 3 adjustable channels (`CH1`, `CH2`, `CH3`, `0–9V`), 1 fixed `5V FIX` channel, and shared `GND` pin. |
| `getChannelCount()` / `getChannel(i)` | Read-only channel inspection. |
| `toggleChannel(i)` / `setChannelEnabled(i, on)` | Turns a channel ON/OFF and refreshes pins. |
| `setChannelVoltage(i, v)` / `adjustVoltage(i, delta)` | Adjusts voltage on adjustable channels clamped to `[0.0V, 9.0V]`. |
| `getChannelPin(i)` / `getGndPin()` | Returns clickable Output pins for wiring. |
| `getFixed5VOutput()` | Returns `5.0V` if `5V FIX` is ON, else `0.0V`. |
| `updatePins()` | Syncs channel pins with their voltages/enabled state and activates `GND`. |

### `grid_sim/model/ComponentFactory.cpp`
| Function | What It Does |
|---|---|
| `ComponentFactory::create(kind, r, c)` | Instantiates the concrete `Component` subclass for `kind` at `(r, c)`. |
| `ComponentFactory::displayName(kind)` | Returns menu label string for `kind`. |

### `grid_sim/model/CircuitGrid.cpp`
| Function | What It Does |
|---|---|
| `CircuitGrid::CircuitGrid()` | Initializes empty `5×5` grid (`cells[5][5]`) and runs initial `simulate()`. |
| `isValidCell(r, c)` / `inputAlreadyDriven(pin)` | Bounds check (`0..4`) and single-driver guardrail check. |
| `getComponentAt(r, c)` | Returns component in cell `(r, c)` or `nullptr`. |
| `placeComponent(kind, r, c)` | Places new factory-created component in an empty cell and simulates. |
| `removeComponent(comp)` | Clears cell, removes all attached wires (prevents dangling pointers), erases component, and simulates. |
| `addWire(a, b, err)` | Checks `Wire::canConnect` + `inputAlreadyDriven`, adds wire, and simulates. |
| `removeWire(w)` | Deletes a single selected wire and simulates. |
| `clearAll()` | Wipes all components and wires. |
| `simulate()` | Updates power supply, resets inputs, runs 12 propagation passes, and collects all active warnings. |
| `getPowerSupply()` / `getComponents()` / `getWires()` / `getWarnings()` | Model accessors for the UI layer. |

### `grid_sim/model/TruthTable.cpp`
| Function | What It Does |
|---|---|
| `readPinOutput(pin)` *(static helper)* | Reads the boolean output of ONLY the selected `Pin` (or `LED::isLit()` if owned by an LED). |
| `TruthTableGenerator::describePinNode(pin)` | Formats a pin's description using its owning cell's unique Cell ID (e.g., `"[C3] 7408 AND Pin 3"`). |
| `TruthTableGenerator::generateForPin(grid, pin)` | Runs pin-level backward DFS from ONLY `pin` (using `DipIC::getUpstreamInputPinsFor()` to isolate single DIP gates), sweeps all $2^N$ combinations, restores live states, and returns `TruthTableData`. |
| `TruthTableGenerator::updateActiveRow(grid, data)` | Updates `activeRowIndex` so the green live highlight tracks button/switch/clock changes without regenerating the table. |

### `grid_sim/ui/DrawHelpers.cpp`
| Function | What It Does |
|---|---|
| `distanceBetween(a, b)` | Euclidean pixel distance (used for pin click hit-testing). |
| `pointToSegmentDistance(p, a, b)` | Shortest distance from mouse `p` to segment `[a, b]` (used for hovering/clicking wires). |
| `drawBox(window, rect, fill, outline, thickness)` | Draws a styled rectangle. |
| `drawCenteredText(...)` / `drawLeftText(...)` | Draws centered or left-aligned SFML text. |
| `drawThickLine(window, a, b, thickness, color)` | Draws a thick wire/leg line using a `TriangleStrip` quad. |
| `formatVoltage(volts)` | Formats voltage to 1 decimal place (`"5.0V"`). |

### `grid_sim/ui/SideMenu.cpp`
| Function | What It Does |
|---|---|
| `SideMenu::SideMenu(...)` | Sets panel bounds and calls `buildLayout()`. |
| `buildLayout()` | Lays out `Select / Wire Mode`, 4 category headers, and 15 component buttons. |
| `handleClick(pos)` | Selects/deselects a `ComponentKind` for placement. |
| `clearSelection()` / `hasSelectedComponent()` / `getSelectedKind()` | Placement mode state helpers. |
| `draw(window, font)` | Renders the left palette panel and highlights the active item. |

### `grid_sim/ui/PowerSupplyPanel.cpp`
| Function | What It Does |
|---|---|
| `PowerSupplyPanel::PowerSupplyPanel(...)` / `buildLayout()` | Positions the 4 channel rows (`[-]`, `[+]`, `ON/OFF`, output pin) and `GND` row. |
| `handleClick(pos, supply)` | Handles clicks on `ON/OFF` and `±0.5V` buttons. |
| `findPinAt(pos, supply)` | Detects clicks/hovers on the 4 channel pins or `GND` pin. |
| `getPinPosition(pin, supply, outPos)` | Returns screen coordinates of any power/GND pin for wire routing. |
| `draw(window, font, supply, selectedPin)` | Renders the top-right 4-channel bench power supply UI. |

### `grid_sim/ui/GridRenderer.cpp`
| Function | What It Does |
|---|---|
| `GridRenderer::GridRenderer(...)` | Centers the `5×5` spaced cell grid (`122×104` cells, `24px` gaps) inside the canvas. |
| `cellRect(r, c)` | Returns pixel rectangle for cell `(r, c)`. |
| `verticalCorridorX(i)` / `horizontalCorridorY(i)` | Center lines of the 6 vertical and 6 horizontal wire-routing gaps. |
| `closestHorizontalCorridor(y)` / `closestVerticalCorridor(x)` | Picks the nearest routing gap for orthogonal turns. |
| `pinScreenPosition(comp, idx)` | Computes pixel location of any pin (14-pin DIP top/bottom vs. left/right standard). |
| `resolvePinPort(pin, grid, supplyPanel, outPort)` | Finds a pin's pixel position and adjacent exit corridor. |
| `computeWirePath(wire, idx, grid, supplyPanel)` | Computes the 90° corridor-routed polyline with 5-lane spacing so wires never cross cells. |
| `cellAt(pos, r, c)` | Checks if mouse is strictly inside one of the `5×5` cells (false in gaps). |
| `pinAt(pos, grid)` | Returns closest clicked/hovered pin on any placed component. |
| `wireAt(pos, grid, supplyPanel)` | Checks every routed segment of every wire within `8px` for hover/click selection. |
| `drawPolyline(...)` | Renders a routed wire polyline with rounded corner caps. |
| `drawPinDot(...)` | Draws a pin circle colored by live voltage/role with gold outline on Outputs. |
| `drawComponent(...)` | Renders a placed DIP IC, LED, Button/Switch, or Logic Gate + burnout/selection overlays. |
| `draw(...)` | Full layered grid render pass: backdrop → spaced cells → routed wires → components & pins. |

### `grid_sim/ui/SimulatorApp.cpp`
| Function | What It Does |
|---|---|
| `SimulatorApp::SimulatorApp()` | Creates the `1280×730` SFML window, loads font, and lays out all UI panels. |
| `loadSystemFont()` | Loads Arial/SegoeUI/DejaVuSans across Windows and Linux/WSL. |
| `handlePinClick(pin)` | Implements 2-click wiring (`wiringStartPin` → `grid.addWire`) with guardrail feedback. |
| `handleBackspaceDelete()` | Deletes the currently selected wire or component (and its wires) on `Backspace`/`Delete`. |
| `handleLeftClick(pos)` | Priority click dispatcher: Clear All → SideMenu → Power pins/buttons → Grid pins → Corridor wires → Grid cells. |
| `drawTopBar()` | Draws the title heading, controls hint, and `Clear All` button. |
| `wrapText(text, maxChars)` *(static helper)* | Word-wraps long messages to fit inside the right status panel. |
| `drawStatusAndWarnings()` | Renders Live Pin Probe, Action/Guardrail feedback, and Overvoltage/Under-voltage Warnings. |
| `run()` | Main 60 FPS event/render loop handling mouse hover, clicks, keyboard shortcuts, and drawing. |
