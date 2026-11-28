#include "LEDView.hpp"
#include "Draw.hpp"
#include "Theme.hpp"
#include <algorithm>
#include <cmath>

LEDView::LEDView(BreadboardView& b, int column, int rowIndex, LEDColor ledColor,
                 bool isOn, int boardIndex)
    : board(b), col(column), row(rowIndex), color(ledColor), lit(isOn), boardIdx(boardIndex) {}

Vector2f LEDView::anodePos() const {
    return board.holePos(col, row, boardIdx);
}

Vector2f LEDView::cathodePos() const {
    return board.holePos(col + 1, row, boardIdx);
}

void LEDView::setOn(bool isOn) {
    lit = isOn;
}

bool LEDView::contains(Vector2f point) const {
    Vector2f a = anodePos();
    Vector2f c = cathodePos();
    float dir = (row <= ROW_E) ? -1.0f : 1.0f;
    float centerX = (a.x + c.x) * 0.5f;
    float bodyY = a.y + dir * (LED_LEG_LENGTH + LED_BODY_RADIUS);
    float dx = point.x - centerX;
    float dy = point.y - bodyY;
    return (dx * dx + dy * dy) <= (LED_BODY_RADIUS + 4.0f) * (LED_BODY_RADIUS + 4.0f);
}

void LEDView::draw(RenderTarget& target) {
    Color on = LED_RED_ON;
    Color off = LED_RED_OFF;
    if (color == LEDColor::Green)  { on = LED_GREEN_ON;  off = LED_GREEN_OFF;  }
    if (color == LEDColor::Yellow) { on = LED_YELLOW_ON; off = LED_YELLOW_OFF; }
    if (color == LEDColor::Blue)   { on = LED_BLUE_ON;   off = LED_BLUE_OFF;   }
    if (color == LEDColor::White)  { on = LED_WHITE_ON;  off = LED_WHITE_OFF;  }

    Color currentColor = lit ? on : off;

    Vector2f a = anodePos();
    Vector2f c = cathodePos();
    float dir = (row <= ROW_E) ? -1.0f : 1.0f;
    float centerX = (a.x + c.x) / 2.0f;
    float baseY = a.y + dir * LED_LEG_LENGTH;
    float bodyY = baseY + dir * LED_BODY_RADIUS;

    // Two metal legs
    drawRect(target, a.x - LED_LEG_WIDTH / 2.0f, std::min(a.y, baseY), LED_LEG_WIDTH, LED_LEG_LENGTH, PIN_COLOR);
    drawRect(target, c.x - LED_LEG_WIDTH / 2.0f, std::min(c.y, baseY), LED_LEG_WIDTH, LED_LEG_LENGTH, PIN_COLOR);

    // Translucent glow when lit
    if (lit) {
        Color glow = on;
        glow.a = 70;
        drawCircle(target, centerX, bodyY, LED_GLOW_RADIUS, glow);
    }

    // LED base rim and dome bulb
    drawRect(target, centerX - LED_BASE_WIDTH / 2.0f, baseY - LED_BASE_HEIGHT / 2.0f,
             LED_BASE_WIDTH, LED_BASE_HEIGHT, currentColor);
    drawCircle(target, centerX, bodyY, LED_BODY_RADIUS, currentColor);
}
