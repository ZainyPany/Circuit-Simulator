#include "grid_sim/ui/DrawHelpers.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>

// Computes Euclidean distance (in pixels) between two 2D points (used for pin click hit-testing).
float distanceBetween(sf::Vector2f a, sf::Vector2f b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Computes the shortest perpendicular distance from mouse point `p` to line segment [a, b]
// (used by GridRenderer::wireAt() to detect when the user hovers or clicks on any wire segment).
float pointToSegmentDistance(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float lenSq = dx * dx + dy * dy;
    if (lenSq < 0.0001f) return distanceBetween(p, a);

    float t = ((p.x - a.x) * dx + (p.y - a.y) * dy) / lenSq;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    sf::Vector2f closest(a.x + t * dx, a.y + t * dy);
    return distanceBetween(p, closest);
}

// Draws a filled rectangle with an outline border at `rect` (used for panels, buttons, cells, and IC bodies).
void drawBox(sf::RenderWindow& window, sf::FloatRect rect,
             sf::Color fill, sf::Color outline, float outlineThickness) {
    sf::RectangleShape box(rect.size);
    box.setPosition(rect.position);
    box.setFillColor(fill);
    box.setOutlineThickness(outlineThickness);
    box.setOutlineColor(outline);
    window.draw(box);
}

// Draws text horizontally and vertically centered around screen coordinates (x, y).
void drawCenteredText(sf::RenderWindow& window, const sf::Font& font,
                      const std::string& str, unsigned int size,
                      sf::Color color, float x, float y) {
    sf::Text text(font, str, size);
    text.setFillColor(color);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x + bounds.size.x / 2.0f,
                    bounds.position.y + bounds.size.y / 2.0f});
    text.setPosition({x, y});
    window.draw(text);
}

// Draws left-aligned text vertically centered at y (used in SideMenu, PowerSupplyPanel, and Status panel).
void drawLeftText(sf::RenderWindow& window, const sf::Font& font,
                  const std::string& str, unsigned int size,
                  sf::Color color, float x, float y) {
    sf::Text text(font, str, size);
    text.setFillColor(color);
    sf::FloatRect bounds = text.getLocalBounds();
    text.setOrigin({bounds.position.x, bounds.position.y + bounds.size.y / 2.0f});
    text.setPosition({x, y});
    window.draw(text);
}

// Draws a thick line segment from point `a` to `b` using a 4-vertex TriangleStrip quad (used for wires and pin legs).
void drawThickLine(sf::RenderWindow& window, sf::Vector2f a, sf::Vector2f b,
                   float thickness, sf::Color color) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.001f) return;

    float offsetX = (-dy / len) * (thickness / 2.0f);
    float offsetY = ( dx / len) * (thickness / 2.0f);

    sf::Vertex quad[4] = {
        {{a.x + offsetX, a.y + offsetY}, color},
        {{a.x - offsetX, a.y - offsetY}, color},
        {{b.x + offsetX, b.y + offsetY}, color},
        {{b.x - offsetX, b.y - offsetY}, color}
    };
    window.draw(quad, 4, sf::PrimitiveType::TriangleStrip);
}

// Formats a float voltage to 1 decimal place (e.g., 3.3f -> "3.3V") for UI readouts.
std::string formatVoltage(float volts) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << volts << "V";
    return oss.str();
}
