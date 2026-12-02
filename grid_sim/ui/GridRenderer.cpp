#include "grid_sim/ui/GridRenderer.hpp"
#include <cmath>
#include <cstdint>
#include "grid_sim/model/AdvancedModules.hpp"
#include "grid_sim/model/DipIC.hpp"
#include "grid_sim/model/IODevices.hpp"
#include "grid_sim/ui/DrawHelpers.hpp"

// Centers the 5x5 spaced cell grid inside `canvasArea` using cell dimensions (cellW x cellH)
// and corridor gap widths (gapWidth x gapHeight) reserved for neat wire routing.
GridRenderer::GridRenderer(sf::FloatRect canvasArea, float cellW, float cellH,
                           float gapWidth, float gapHeight)
    : canvasBounds(canvasArea),
      cellWidth(cellW),
      cellHeight(cellH),
      gapX(gapWidth),
      gapY(gapHeight) {
    float totalW = CircuitGrid::COLS * cellWidth + (CircuitGrid::COLS - 1) * gapX;
    float totalH = CircuitGrid::ROWS * cellHeight + (CircuitGrid::ROWS - 1) * gapY;
    origin.x = canvasBounds.position.x + (canvasBounds.size.x - totalW) * 0.5f;
    origin.y = canvasBounds.position.y + (canvasBounds.size.y - totalH) * 0.5f;
}

// Returns the exact screen rectangle for grid cell (row, col), accounting for cell spacing gaps.
sf::FloatRect GridRenderer::cellRect(int row, int col) const {
    return sf::FloatRect(
        {origin.x + col * (cellWidth + gapX), origin.y + row * (cellHeight + gapY)},
        {cellWidth, cellHeight}
    );
}

// Returns the center X coordinate of vertical wire-routing corridor `index` (0 = left edge, 1..4 = interior gaps, 5 = right edge).
float GridRenderer::verticalCorridorX(int index) const {
    if (index <= 0) return origin.x - gapX * 0.5f;
    if (index >= CircuitGrid::COLS) {
        return origin.x + CircuitGrid::COLS * cellWidth + (CircuitGrid::COLS - 1) * gapX + gapX * 0.5f;
    }
    return origin.x + index * (cellWidth + gapX) - gapX * 0.5f;
}

// Returns the center Y coordinate of horizontal wire-routing corridor `index` (0 = top edge, 1..4 = interior gaps, 5 = bottom edge).
float GridRenderer::horizontalCorridorY(int index) const {
    if (index <= 0) return origin.y - gapY * 0.5f;
    if (index >= CircuitGrid::ROWS) {
        return origin.y + CircuitGrid::ROWS * cellHeight + (CircuitGrid::ROWS - 1) * gapY + gapY * 0.5f;
    }
    return origin.y + index * (cellHeight + gapY) - gapY * 0.5f;
}

// Finds which horizontal routing gap (0..5) is closest to a given Y coordinate.
int GridRenderer::closestHorizontalCorridor(float y) const {
    int best = 0;
    float bestDiff = std::fabs(y - horizontalCorridorY(0));
    for (int i = 1; i <= CircuitGrid::ROWS; ++i) {
        float diff = std::fabs(y - horizontalCorridorY(i));
        if (diff < bestDiff) {
            bestDiff = diff;
            best = i;
        }
    }
    return best;
}

// Finds which vertical routing gap (0..5) is closest to a given X coordinate.
int GridRenderer::closestVerticalCorridor(float x) const {
    int best = 0;
    float bestDiff = std::fabs(x - verticalCorridorX(0));
    for (int i = 1; i <= CircuitGrid::COLS; ++i) {
        float diff = std::fabs(x - verticalCorridorX(i));
        if (diff < bestDiff) {
            bestDiff = diff;
            best = i;
        }
    }
    return best;
}

// Maps a component's pin index to its exact pixel position on screen:
//   - 14-pin DIP IC: Pins 1..7 along bottom edge, Pins 14..8 along top edge.
//   - Other components: Input pins evenly spaced along left edge, Output pins along right edge.
sf::Vector2f GridRenderer::pinScreenPosition(const Component& comp, std::size_t pinIndex) const {
    sf::FloatRect cell = cellRect(comp.getRow(), comp.getCol());

    // 14-pin DIP IC layout: Pins 1..7 along bottom edge, Pins 14..8 along top edge
    if (comp.getDeviceType() == "DIP_IC" && comp.getPinCount() == 14) {
        int pinNum = static_cast<int>(pinIndex) + 1;
        float startX = cell.position.x + 14.0f;
        float spacing = (cell.size.x - 28.0f) / 6.0f;
        if (pinNum <= 7) {
            return {startX + (pinNum - 1) * spacing, cell.position.y + cell.size.y - 7.0f};
        }
        return {startX + (14 - pinNum) * spacing, cell.position.y + 7.0f};
    }

    // Standard components: Inputs on left edge, Outputs on right edge
    const Pin* target = comp.getPin(pinIndex);
    bool isOut = (target != nullptr && target->getDirection() == Pin::Direction::Output);

    int sideCount = 0;
    int sideIdx = 0;
    for (std::size_t i = 0; i < comp.getPinCount(); ++i) {
        bool outI = (comp.getPin(i)->getDirection() == Pin::Direction::Output);
        if (outI == isOut) {
            if (i == pinIndex) sideIdx = sideCount;
            ++sideCount;
        }
    }

    float px = isOut ? (cell.position.x + cell.size.x - 8.0f) : (cell.position.x + 8.0f);
    float py = cell.position.y + cell.size.y * (static_cast<float>(sideIdx + 1) / static_cast<float>(sideCount + 1));
    return {px, py};
}

// Determines both the pixel location of `pin` (whether on the PowerSupply or a grid Component)
// and which adjacent routing gap corridor it exits into.
bool GridRenderer::resolvePinPort(const Pin* pin, const CircuitGrid& grid,
                                  const PowerSupplyPanel& supplyPanel, PinPort& outPort) const {
    if (pin == nullptr) return false;

    sf::Vector2f supplyPos;
    if (supplyPanel.getPinPosition(pin, grid.getPowerSupply(), supplyPos)) {
        outPort.pinPos = supplyPos;
        outPort.entersVerticalCorridor = true;
        outPort.corridorIndex = CircuitGrid::COLS; // Right perimeter corridor
        return true;
    }

    const std::vector<std::unique_ptr<Component>>& comps = grid.getComponents();
    for (std::size_t i = 0; i < comps.size(); ++i) {
        for (std::size_t p = 0; p < comps[i]->getPinCount(); ++p) {
            if (comps[i]->getPin(p) == pin) {
                outPort.pinPos = pinScreenPosition(*comps[i], p);
                if (comps[i]->getDeviceType() == "DIP_IC" && comps[i]->getPinCount() == 14) {
                    outPort.entersVerticalCorridor = false;
                    // Pins 1..7 (bottom) -> row + 1 gap; Pins 14..8 (top) -> row gap
                    outPort.corridorIndex = (p < 7) ? (comps[i]->getRow() + 1) : comps[i]->getRow();
                } else {
                    outPort.entersVerticalCorridor = true;
                    bool isOut = (pin->getDirection() == Pin::Direction::Output);
                    outPort.corridorIndex = isOut ? (comps[i]->getCol() + 1) : comps[i]->getCol();
                }
                return true;
            }
        }
    }
    return false;
}

// Orthogonal Corridor Wire Router: builds a list of 90-degree polyline waypoints strictly inside
// the 24px gaps between cells so wires never cross over components. Uses a 5-lane offset per
// corridor (-7, -3.5, 0, +3.5, +7 px) so parallel wires remain separated and individually clickable.
std::vector<sf::Vector2f> GridRenderer::computeWirePath(const Wire* wire, std::size_t wireIndex,
                                                        const CircuitGrid& grid,
                                                        const PowerSupplyPanel& supplyPanel) const {
    std::vector<sf::Vector2f> pts;
    PinPort a, b;
    if (!resolvePinPort(wire->getSource(), grid, supplyPanel, a) ||
        !resolvePinPort(wire->getDestination(), grid, supplyPanel, b)) {
        return pts;
    }

    // Spread parallel wires across 5 neat lanes inside each 24px gap (-7, -3.5, 0, +3.5, +7)
    float lane = (static_cast<float>(wireIndex % 5) - 2.0f) * 3.5f;

    auto corridorPoint = [&](const PinPort& port) -> sf::Vector2f {
        if (port.entersVerticalCorridor) {
            return {verticalCorridorX(port.corridorIndex) + lane, port.pinPos.y};
        }
        return {port.pinPos.x, horizontalCorridorY(port.corridorIndex) + lane};
    };

    sf::Vector2f p1 = corridorPoint(a);
    sf::Vector2f p2 = corridorPoint(b);

    pts.push_back(a.pinPos);
    pts.push_back(p1);

    if (a.entersVerticalCorridor && b.entersVerticalCorridor) {
        if (a.corridorIndex != b.corridorIndex) {
            int hIdx = closestHorizontalCorridor((p1.y + p2.y) * 0.5f);
            float hy = horizontalCorridorY(hIdx) + lane;
            pts.push_back({p1.x, hy});
            pts.push_back({p2.x, hy});
        }
    } else if (!a.entersVerticalCorridor && !b.entersVerticalCorridor) {
        if (a.corridorIndex != b.corridorIndex) {
            int vIdx = closestVerticalCorridor((p1.x + p2.x) * 0.5f);
            float vx = verticalCorridorX(vIdx) + lane;
            pts.push_back({vx, p1.y});
            pts.push_back({vx, p2.y});
        }
    } else if (a.entersVerticalCorridor && !b.entersVerticalCorridor) {
        pts.push_back({p1.x, p2.y});
    } else {
        pts.push_back({p2.x, p1.y});
    }

    pts.push_back(p2);
    pts.push_back(b.pinPos);
    return pts;
}

// Hit-tests whether `mousePos` is strictly inside one of the 5x5 cell rectangles (returns false in gaps).
bool GridRenderer::cellAt(sf::Vector2f mousePos, int& outRow, int& outCol) const {
    for (int r = 0; r < CircuitGrid::ROWS; ++r) {
        for (int c = 0; c < CircuitGrid::COLS; ++c) {
            if (cellRect(r, c).contains(mousePos)) {
                outRow = r;
                outCol = c;
                return true;
            }
        }
    }
    return false;
}

// Hit-tests all placed component pins and returns the closest Pin* within click radius (or nullptr).
Pin* GridRenderer::pinAt(sf::Vector2f mousePos, const CircuitGrid& grid) const {
    Pin* best = nullptr;
    float bestDist = 12.0f;

    const std::vector<std::unique_ptr<Component>>& comps = grid.getComponents();
    for (std::size_t i = 0; i < comps.size(); ++i) {
        float hitRadius = (comps[i]->getDeviceType() == "DIP_IC") ? 7.5f : 12.0f;
        for (std::size_t p = 0; p < comps[i]->getPinCount(); ++p) {
            sf::Vector2f pos = pinScreenPosition(*comps[i], p);
            float d = distanceBetween(mousePos, pos);
            if (d <= hitRadius && d < bestDist) {
                bestDist = d;
                best = comps[i]->getPin(p);
            }
        }
    }
    return best;
}

// Hit-tests every segment of every routed wire polyline within 8px so users can hover, click, and delete wires.
Wire* GridRenderer::wireAt(sf::Vector2f mousePos, const CircuitGrid& grid,
                           const PowerSupplyPanel& supplyPanel) const {
    Wire* best = nullptr;
    float bestDist = 8.0f;

    const std::vector<std::unique_ptr<Wire>>& wires = grid.getWires();
    for (std::size_t i = 0; i < wires.size(); ++i) {
        std::vector<sf::Vector2f> pts = computeWirePath(wires[i].get(), i, grid, supplyPanel);
        for (std::size_t s = 0; s + 1 < pts.size(); ++s) {
            float d = pointToSegmentDistance(mousePos, pts[s], pts[s + 1]);
            if (d < bestDist) {
                bestDist = d;
                best = wires[i].get();
            }
        }
    }
    return best;
}

// Draws a multi-segment orthogonal wire with circular corner caps at every bend for smooth 90-degree joints.
void GridRenderer::drawPolyline(sf::RenderWindow& window, const std::vector<sf::Vector2f>& pts,
                                float thickness, sf::Color color) const {
    float radius = thickness * 0.5f;
    for (std::size_t i = 0; i + 1 < pts.size(); ++i) {
        drawThickLine(window, pts[i], pts[i + 1], thickness, color);
        sf::CircleShape cap(radius);
        cap.setOrigin({radius, radius});
        cap.setPosition(pts[i]);
        cap.setFillColor(color);
        window.draw(cap);
    }
    if (!pts.empty()) {
        sf::CircleShape endCap(radius);
        endCap.setOrigin({radius, radius});
        endCap.setPosition(pts.back());
        endCap.setFillColor(color);
        window.draw(endCap);
    }
}

// Draws one pin circle colored by live voltage/role (green=HIGH, red=Overvoltage/VCC, blue=GND, amber=Weak),
// with a gold outline on Outputs, yellow halo when wiring, and cyan halo when selected for Truth Table.
void GridRenderer::drawPinDot(sf::RenderWindow& window, sf::Vector2f pos,
                              const Pin* pin, bool isWiringStart, bool isNodeSelected, float radius) const {
    if (isWiringStart) {
        sf::CircleShape ring(radius + 3.8f);
        ring.setOrigin({radius + 3.8f, radius + 3.8f});
        ring.setPosition(pos);
        ring.setFillColor(sf::Color(255, 220, 70));
        window.draw(ring);
    } else if (isNodeSelected) {
        sf::CircleShape ring(radius + 3.5f);
        ring.setOrigin({radius + 3.5f, radius + 3.5f});
        ring.setPosition(pos);
        ring.setFillColor(sf::Color(80, 215, 255));
        window.draw(ring);
    }

    sf::Color fill(155, 165, 185);
    if (pin->isOvervoltage()) {
        fill = sf::Color(255, 55, 55);
    } else if (pin->getRole() == Pin::Role::Vcc) {
        fill = pin->isHigh() ? sf::Color(240, 80, 80) : sf::Color(130, 60, 60);
    } else if (pin->getRole() == Pin::Role::Gnd) {
        fill = pin->isConnectedToGnd() ? sf::Color(80, 135, 225) : sf::Color(70, 78, 95);
    } else if (pin->isHigh()) {
        fill = sf::Color(70, 235, 110);
    } else if (pin->isUndefined()) {
        fill = sf::Color(245, 190, 60);
    }

    sf::CircleShape dot(radius);
    dot.setOrigin({radius, radius});
    dot.setPosition(pos);
    dot.setFillColor(fill);
    dot.setOutlineThickness(1.5f);
    dot.setOutlineColor(pin->getDirection() == Pin::Direction::Output
                        ? sf::Color(245, 200, 80)
                        : sf::Color(22, 26, 34));
    window.draw(dot);
}

// Draws a single placed Component inside its grid cell (handles DIP_IC, LED, PROBE, CLOCK, PUSH_BTN/SWITCH,
// and LogicGates), its visible unique Cell ID badge ("A1"-"E5"), and burnout/selection overlays.
void GridRenderer::drawComponent(sf::RenderWindow& window, const sf::Font& font,
                                 const Component& comp, bool isSelected,
                                 const Pin* wiringStartPin, const Pin* selectedNodePin) const {
    sf::FloatRect cell = cellRect(comp.getRow(), comp.getCol());
    sf::Vector2f center(cell.position.x + cell.size.x * 0.5f, cell.position.y + cell.size.y * 0.5f);

    // Selection or Health warning highlight on cell
    if (comp.getHealth() == HealthStatus::BurnedOut) {
        drawBox(window, cell, sf::Color(90, 24, 24, 160), sf::Color(255, 65, 65), 2.5f);
    } else if (comp.getHealth() == HealthStatus::UnderVoltage) {
        drawBox(window, cell, sf::Color(85, 65, 20, 130), sf::Color(245, 190, 60), 2.2f);
    } else if (isSelected) {
        drawBox(window, cell, sf::Color(40, 85, 125, 110), sf::Color(90, 210, 255), 2.5f);
    }

    if (comp.getDeviceType() == "DIP_IC") {
        sf::FloatRect body({cell.position.x + 8.0f, cell.position.y + 20.0f},
                           {cell.size.x - 16.0f, cell.size.y - 40.0f});
        for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
            sf::Vector2f pPos = pinScreenPosition(comp, p);
            float edgeY = (p < 7) ? (body.position.y + body.size.y) : body.position.y;
            drawThickLine(window, {pPos.x, edgeY}, pPos, 3.0f, sf::Color(175, 180, 192));
        }

        drawBox(window, body, sf::Color(35, 39, 50), sf::Color(150, 160, 180), 1.8f);
        // Visible unique Cell ID + chip model centered inside DIP IC body (avoids overlapping pins)
        drawCenteredText(window, font, "[" + comp.getCellId() + "] " + comp.getLabel(), 11,
                         sf::Color(235, 242, 252), center.x - 4.0f, center.y);

        // Pin labels inside DIP IC (1..7 bottom, 14..8 top)
        for (int pinNum = 1; pinNum <= 14; ++pinNum) {
            sf::Vector2f pPos = pinScreenPosition(comp, static_cast<std::size_t>(pinNum - 1));
            float textY = (pinNum <= 7) ? (body.position.y + body.size.y - 8.0f) : (body.position.y + 8.0f);
            std::string tag = std::to_string(pinNum);
            sf::Color col(165, 175, 195);
            if (pinNum == 14) { tag = "V"; col = sf::Color(250, 110, 110); }
            if (pinNum == 7)  { tag = "G"; col = sf::Color(120, 175, 250); }
            drawCenteredText(window, font, tag, 9, col, pPos.x, textY);
        }

        // Power LED dot on DIP IC right side
        const DipIC* dip = dynamic_cast<const DipIC*>(&comp);
        if (dip != nullptr) {
            sf::CircleShape pwr(4.0f);
            pwr.setOrigin({4.0f, 4.0f});
            pwr.setPosition({body.position.x + body.size.x - 8.0f, center.y});
            pwr.setFillColor(dip->isPowered() ? sf::Color(70, 240, 110) : sf::Color(145, 45, 45));
            window.draw(pwr);
        }

        for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
            const Pin* pin = comp.getPin(p);
            drawPinDot(window, pinScreenPosition(comp, p), pin,
                       pin == wiringStartPin, pin == selectedNodePin, 4.8f);
        }
    } else {
        // Draw crisp Cell ID badge in top-left corner of every non-DIP placed cell
        sf::FloatRect badge({cell.position.x + 4.0f, cell.position.y + 4.0f}, {26.0f, 15.0f});
        drawBox(window, badge, sf::Color(35, 58, 92), sf::Color(105, 185, 245), 1.0f);
        drawCenteredText(window, font, comp.getCellId(), 10, sf::Color(230, 245, 255),
                         badge.position.x + badge.size.x * 0.5f,
                         badge.position.y + badge.size.y * 0.5f);

        if (comp.getDeviceType() == "LED") {
            const LED* led = dynamic_cast<const LED*>(&comp);
            sf::Color onCol(255, 70, 70), offCol(115, 35, 35);
            if (led != nullptr) {
                if (led->getColor() == LED::Color::Green)  { onCol = sf::Color(70, 240, 110); offCol = sf::Color(30, 95, 45); }
                if (led->getColor() == LED::Color::Blue)   { onCol = sf::Color(80, 165, 255); offCol = sf::Color(35, 65, 115); }
                if (led->getColor() == LED::Color::Yellow) { onCol = sf::Color(255, 225, 70); offCol = sf::Color(115, 100, 35); }
            }
            bool isLit = (led != nullptr && led->isLit());

            sf::Vector2f pinPos = pinScreenPosition(comp, 0);
            drawThickLine(window, pinPos, center, 3.5f, sf::Color(175, 180, 192));

            if (isLit) {
                sf::Color glow = onCol;
                glow.a = 80;
                sf::CircleShape halo(32.0f);
                halo.setOrigin({32.0f, 32.0f});
                halo.setPosition(center);
                halo.setFillColor(glow);
                window.draw(halo);
            }

            sf::CircleShape bulb(22.0f);
            bulb.setOrigin({22.0f, 22.0f});
            bulb.setPosition(center);
            bulb.setFillColor(isLit ? onCol : offCol);
            bulb.setOutlineThickness(2.0f);
            bulb.setOutlineColor(sf::Color(220, 225, 235));
            window.draw(bulb);

            drawCenteredText(window, font, comp.getLabel(), 11, sf::Color(225, 230, 240), center.x, cell.position.y + cell.size.y - 12.0f);
            const Pin* pin = comp.getPin(0);
            drawPinDot(window, pinPos, pin, pin == wiringStartPin, pin == selectedNodePin, 6.0f);
        } else if (comp.getDeviceType() == "PROBE") {
            const LogicProbe* probe = dynamic_cast<const LogicProbe*>(&comp);
            bool high = (probe != nullptr && probe->isHigh());
            float volts = (probe != nullptr) ? probe->getMeasuredVoltage() : 0.0f;

            sf::Vector2f pinPos = pinScreenPosition(comp, 0);
            drawThickLine(window, pinPos, center, 3.5f, sf::Color(175, 180, 192));

            sf::FloatRect body({cell.position.x + 22.0f, cell.position.y + 22.0f},
                               {cell.size.x - 36.0f, cell.size.y - 40.0f});
            drawBox(window, body, sf::Color(22, 26, 36),
                    high ? sf::Color(70, 235, 110) : sf::Color(120, 130, 150), 2.0f);
            drawCenteredText(window, font, high ? "1" : "0", 24,
                             high ? sf::Color(70, 245, 115) : sf::Color(165, 175, 195),
                             body.position.x + body.size.x * 0.5f, center.y - 6.0f);
            drawCenteredText(window, font, formatVoltage(volts), 11, sf::Color(190, 205, 225),
                             body.position.x + body.size.x * 0.5f, center.y + 18.0f);
            const Pin* pin = comp.getPin(0);
            drawPinDot(window, pinPos, pin, pin == wiringStartPin, pin == selectedNodePin, 6.0f);
        } else if (comp.getDeviceType() == "CLOCK") {
            const ClockSource* clk = dynamic_cast<const ClockSource*>(&comp);
            bool on = (clk != nullptr && clk->isOn());
            bool running = (clk != nullptr && clk->isRunning());
            sf::Vector2f pinPos = pinScreenPosition(comp, 0);
            drawThickLine(window, center, pinPos, 3.5f, sf::Color(175, 180, 192));

            sf::FloatRect body({cell.position.x + 16.0f, cell.position.y + 23.0f},
                               {cell.size.x - 38.0f, cell.size.y - 42.0f});
            sf::Color fill = on ? sf::Color(35, 135, 150) : sf::Color(42, 62, 78);
            drawBox(window, body, fill, sf::Color(120, 215, 240), 2.0f);
            drawCenteredText(window, font, "CLK 1Hz", 12, sf::Color::White,
                             body.position.x + body.size.x * 0.5f, center.y - 10.0f);
            drawCenteredText(window, font, on ? "HIGH (1)" : "LOW (0)", 11, sf::Color(235, 248, 255),
                             body.position.x + body.size.x * 0.5f, center.y + 6.0f);
            drawCenteredText(window, font, running ? "running" : "paused", 9, sf::Color(195, 225, 235),
                             body.position.x + body.size.x * 0.5f, center.y + 20.0f);
            const Pin* pin = comp.getPin(0);
            drawPinDot(window, pinPos, pin, pin == wiringStartPin, pin == selectedNodePin, 6.0f);
        } else if (comp.getDeviceType() == "PUSH_BTN" || comp.getDeviceType() == "SWITCH") {
            const Switch* sw = dynamic_cast<const Switch*>(&comp);
            bool on = (sw != nullptr && sw->isOn());
            sf::Vector2f pinPos = pinScreenPosition(comp, 0);
            drawThickLine(window, center, pinPos, 3.5f, sf::Color(175, 180, 192));

            sf::FloatRect body({cell.position.x + 18.0f, cell.position.y + 24.0f},
                               {cell.size.x - 42.0f, cell.size.y - 44.0f});
            sf::Color fill = on ? sf::Color(230, 145, 45) : sf::Color(60, 68, 86);
            drawBox(window, body, fill, sf::Color(210, 215, 228), 2.0f);
            drawCenteredText(window, font, comp.getLabel(), 13, sf::Color::White,
                             body.position.x + body.size.x * 0.5f, center.y - 7.0f);
            drawCenteredText(window, font, on ? "ON (1)" : "OFF (0)", 11, sf::Color(240, 240, 240),
                             body.position.x + body.size.x * 0.5f, center.y + 12.0f);
            const Pin* pin = comp.getPin(0);
            drawPinDot(window, pinPos, pin, pin == wiringStartPin, pin == selectedNodePin, 6.0f);
        } else if (comp.getDeviceType() == "SEVEN_SEG") {
            const SevenSegmentDisplay* seg = dynamic_cast<const SevenSegmentDisplay*>(&comp);
            sf::FloatRect body({cell.position.x + 24.0f, cell.position.y + 20.0f},
                               {cell.size.x - 36.0f, cell.size.y - 28.0f});
            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                sf::Vector2f pPos = pinScreenPosition(comp, p);
                drawThickLine(window, {body.position.x, pPos.y}, pPos, 3.0f, sf::Color(175, 180, 192));
            }
            drawBox(window, body, sf::Color(18, 20, 26), sf::Color(140, 150, 170), 1.8f);

            // Draw the 7 LED segments (a, b, c, d, e, f, g) centered inside the display housing
            float sx = body.position.x + body.size.x * 0.5f;
            float sy = body.position.y + body.size.y * 0.5f;
            float segW = 24.0f;
            float segH = 22.0f;
            float t = 4.5f;

            sf::FloatRect segRects[7] = {
                {{sx - segW * 0.5f, sy - segH - t * 0.5f},       {segW, t}}, // a (top)
                {{sx + segW * 0.5f, sy - segH + t * 0.3f},       {t, segH - t * 0.5f}}, // b (top-right)
                {{sx + segW * 0.5f, sy + t * 0.3f},              {t, segH - t * 0.5f}}, // c (bot-right)
                {{sx - segW * 0.5f, sy + segH - t * 0.5f},       {segW, t}}, // d (bottom)
                {{sx - segW * 0.5f - t, sy + t * 0.3f},          {t, segH - t * 0.5f}}, // e (bot-left)
                {{sx - segW * 0.5f - t, sy - segH + t * 0.3f},   {t, segH - t * 0.5f}}, // f (top-left)
                {{sx - segW * 0.5f, sy - t * 0.5f},              {segW, t}}  // g (middle)
            };

            for (int s = 0; s < 7; ++s) {
                bool on = (seg != nullptr && seg->isSegmentOn(s));
                sf::Color col = on ? sf::Color(255, 65, 65) : sf::Color(48, 32, 34);
                drawBox(window, segRects[s], col, col, 0.0f);
            }

            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                const Pin* pin = comp.getPin(p);
                drawPinDot(window, pinScreenPosition(comp, p), pin,
                           pin == wiringStartPin, pin == selectedNodePin, 5.2f);
            }
        } else if (comp.getDeviceType() == "SHIFT_REG") {
            const ShiftRegister4* sr = dynamic_cast<const ShiftRegister4*>(&comp);
            sf::FloatRect body({cell.position.x + 18.0f, cell.position.y + 22.0f},
                               {cell.size.x - 36.0f, cell.size.y - 30.0f});
            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                sf::Vector2f pPos = pinScreenPosition(comp, p);
                float edgeX = (comp.getPin(p)->getDirection() == Pin::Direction::Output)
                              ? (body.position.x + body.size.x) : body.position.x;
                drawThickLine(window, {edgeX, pPos.y}, pPos, 3.0f, sf::Color(175, 180, 192));
            }
            drawBox(window, body, sf::Color(38, 44, 58), sf::Color(150, 175, 210), 1.8f);
            drawCenteredText(window, font, "SHIFT 4b", 11, sf::Color(235, 240, 250), center.x, center.y - 6.0f);

            std::string bitsStr = "0000";
            if (sr != nullptr) {
                bitsStr = std::string(1, sr->getBit(3) ? '1' : '0') +
                          std::string(1, sr->getBit(2) ? '1' : '0') +
                          std::string(1, sr->getBit(1) ? '1' : '0') +
                          std::string(1, sr->getBit(0) ? '1' : '0');
            }
            drawCenteredText(window, font, bitsStr, 13, sf::Color(85, 240, 130), center.x, center.y + 12.0f);

            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                const Pin* pin = comp.getPin(p);
                drawPinDot(window, pinScreenPosition(comp, p), pin,
                           pin == wiringStartPin, pin == selectedNodePin, 5.0f);
            }
        } else {
            // Single Logic Gate (AND, OR, NOT, NAND, NOR, XOR, XNOR) & MUX / DEMUX
            sf::FloatRect body({cell.position.x + 20.0f, cell.position.y + 23.0f},
                               {cell.size.x - 40.0f, cell.size.y - 42.0f});
            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                sf::Vector2f pPos = pinScreenPosition(comp, p);
                float edgeX = (comp.getPin(p)->getDirection() == Pin::Direction::Output)
                              ? (body.position.x + body.size.x) : body.position.x;
                drawThickLine(window, {edgeX, pPos.y}, pPos, 3.5f, sf::Color(175, 180, 192));
            }

            drawBox(window, body, sf::Color(44, 50, 64), sf::Color(160, 172, 195), 2.0f);
            drawCenteredText(window, font, comp.getLabel(),
                             (comp.getLabel().size() > 5) ? 11u : 15u,
                             sf::Color(240, 244, 252), center.x, center.y + 2.0f);

            for (std::size_t p = 0; p < comp.getPinCount(); ++p) {
                const Pin* pin = comp.getPin(p);
                drawPinDot(window, pinScreenPosition(comp, p), pin,
                           pin == wiringStartPin, pin == selectedNodePin, 5.5f);
            }
        }
    }

    if (comp.getHealth() == HealthStatus::BurnedOut) {
        drawCenteredText(window, font, "BURNED!", 11, sf::Color(255, 90, 90), center.x + 14.0f, cell.position.y + 11.0f);
    }
}

// Layered render pass for the center area: backdrop -> 5x5 spaced cells (with Cell IDs) -> routed wires -> components & pins.
void GridRenderer::draw(sf::RenderWindow& window, const sf::Font& font,
                        const CircuitGrid& grid, const PowerSupplyPanel& supplyPanel,
                        const Component* selectedComp, const Wire* selectedWire,
                        const Wire* hoveredWire, const Pin* wiringStartPin,
                        const Pin* selectedNodePin) const {
    // 1. Dark routing-corridor canvas backdrop
    drawBox(window, canvasBounds, sf::Color(21, 24, 33), sf::Color(45, 52, 68), 1.5f);

    // 2. Draw 5x5 spaced grid cells with subtle Cell ID watermark (A1..E5) on empty cells
    for (int r = 0; r < CircuitGrid::ROWS; ++r) {
        for (int c = 0; c < CircuitGrid::COLS; ++c) {
            sf::FloatRect cell = cellRect(r, c);
            drawBox(window, cell, sf::Color(32, 36, 48), sf::Color(56, 64, 84), 1.5f);
            if (grid.getComponentAt(r, c) == nullptr) {
                drawLeftText(window, font, Component::makeCellId(r, c), 10,
                             sf::Color(76, 86, 110), cell.position.x + 6.0f, cell.position.y + 11.0f);
            }
        }
    }

    // 3. Draw all routed wires neatly in the corridor gaps using 5 distinct cycling colors
    const sf::Color wirePalette[5] = {
        sf::Color(70, 210, 255),  // 0: Cyan
        sf::Color(255, 165, 55),  // 1: Orange
        sf::Color(235, 105, 225), // 2: Magenta
        sf::Color(110, 235, 95),  // 3: Lime Green
        sf::Color(250, 230, 75)   // 4: Yellow
    };

    const std::vector<std::unique_ptr<Wire>>& wires = grid.getWires();
    for (std::size_t i = 0; i < wires.size(); ++i) {
        const Wire* w = wires[i].get();
        std::vector<sf::Vector2f> pts = computeWirePath(w, i, grid, supplyPanel);
        if (pts.size() < 2) continue;

        if (w == selectedWire) {
            drawPolyline(window, pts, 8.0f, sf::Color(255, 255, 255));
        } else if (w == hoveredWire) {
            drawPolyline(window, pts, 6.8f, sf::Color(175, 225, 255, 190));
        }

        // Base color from the 5-color palette; bright & thick when HIGH/active, dimmed when LOW
        sf::Color base = wirePalette[w->getColorIndex() % 5];
        bool activeSignal = w->isHigh() ||
                            (w->getSource()->getRole() == Pin::Role::Gnd && w->getSource()->isConnectedToGnd());

        sf::Color wireCol = base;
        float thickness = 4.0f;
        if (w->isOvervoltage()) {
            wireCol = sf::Color(255, 55, 55); // Red danger highlight for >5.5V
            thickness = 4.5f;
        } else if (!activeSignal) {
            wireCol = sf::Color(
                static_cast<std::uint8_t>(base.r * 0.55f),
                static_cast<std::uint8_t>(base.g * 0.55f),
                static_cast<std::uint8_t>(base.b * 0.55f)
            );
            thickness = 3.0f;
        }

        drawPolyline(window, pts, thickness, wireCol);
    }

    // 4. Draw all placed components & their pins on top
    const std::vector<std::unique_ptr<Component>>& comps = grid.getComponents();
    for (std::size_t i = 0; i < comps.size(); ++i) {
        drawComponent(window, font, *comps[i], comps[i].get() == selectedComp,
                      wiringStartPin, selectedNodePin);
    }
}
