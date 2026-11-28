#include "WireView.hpp"
#include "Draw.hpp"
#include "Theme.hpp"
#include <algorithm>
#include <cmath>

Color wireSfmlColor(WireColor c) {
    switch (c) {
        case WireColor::Red:   return RED_WIRE;
        case WireColor::Green: return GREEN_WIRE;
        case WireColor::Blue:  return BLUE_WIRE;
        case WireColor::Black: return BLACK_WIRE;
        case WireColor::White: return WHITE_WIRE;
    }
    return RED_WIRE;
}

string wireColorName(WireColor c) {
    switch (c) {
        case WireColor::Red:   return "Red";
        case WireColor::Green: return "Green";
        case WireColor::Blue:  return "Blue";
        case WireColor::Black: return "Black";
        case WireColor::White: return "White";
    }
    return "Red";
}

WireView::WireView(Vector2f from, Vector2f to, Color wireColor)
    : start(from), end(to), color(wireColor) {}

WireView::WireView(Vector2f from, Vector2f to, WireColor wireColor)
    : start(from), end(to), color(wireSfmlColor(wireColor)) {}

void WireView::draw(RenderTarget& target) {
    float middleY = (start.y + end.y) / 2.0f;

    float y1 = std::min(start.y, middleY);
    float h1 = std::abs(middleY - start.y);
    drawRect(target, start.x - WIRE_THICKNESS / 2.0f, y1, WIRE_THICKNESS, h1, color);

    float x2 = std::min(start.x, end.x);
    float w2 = std::abs(end.x - start.x);
    drawRect(target, x2, middleY - WIRE_THICKNESS / 2.0f, w2, WIRE_THICKNESS, color);

    float y3 = std::min(middleY, end.y);
    float h3 = std::abs(end.y - middleY);
    drawRect(target, end.x - WIRE_THICKNESS / 2.0f, y3, WIRE_THICKNESS, h3, color);

    float radius = WIRE_THICKNESS / 2.0f;
    drawCircle(target, start.x, start.y, radius, color);
    drawCircle(target, start.x, middleY, radius, color);
    drawCircle(target, end.x, middleY, radius, color);
    drawCircle(target, end.x, end.y, radius, color);
}
