#include "hardware/OutputViews.hpp"
#include "hardware/Draw.hpp"
#include "hardware/Theme.hpp"

// ============================================================================
// 1. SevenSegView
// ============================================================================
static const uint8_t DIGIT_MASKS[16] = {
    0x3F, // 0: a b c d e f
    0x06, // 1: b c
    0x5B, // 2: a b d e g
    0x4F, // 3: a b c d g
    0x66, // 4: b c f g
    0x6D, // 5: a c d f g
    0x7D, // 6: a c d e f g
    0x07, // 7: a b c
    0x7F, // 8: a b c d e f g
    0x6F, // 9: a b c d f g
    0x77, // A
    0x7C, // b
    0x39, // C
    0x5E, // d
    0x79, // E
    0x71  // F
};

SevenSegView::SevenSegView(BreadboardView& b, int col, Color segColor,
                           uint8_t initialSegments, int boardIndex)
    : board(b), firstCol(col), segments(initialSegments), onColor(segColor), boardIdx(boardIndex) {}

void SevenSegView::setDigit(int digit) {
    if (digit >= 0 && digit <= 15) {
        segments = DIGIT_MASKS[digit];
    } else {
        segments = 0;
    }
}

Vector2f SevenSegView::pinPos(int pin) const {
    if (pin <= 5) {
        return board.holePos(firstCol + pin - 1, ROW_F, boardIdx);
    }
    return board.holePos(firstCol + 10 - pin, ROW_E, boardIdx);
}

bool SevenSegView::contains(Vector2f point) const {
    Vector2f tl = board.holePos(firstCol, ROW_E, boardIdx);
    Vector2f br = board.holePos(firstCol + 4, ROW_F, boardIdx);
    FloatRect box({tl.x - 10.0f, tl.y + 4.0f}, {(br.x - tl.x) + 20.0f, (br.y - tl.y) - 8.0f});
    return box.contains(point);
}

void SevenSegView::draw(RenderTarget& target) {
    // 1. Draw 10 metal pins
    for (int pin = 1; pin <= 10; pin++) {
        Vector2f p = pinPos(pin);
        bool onTop = (pin > 5);
        float pinY = onTop ? (p.y - 1.0f) : (p.y - 9.0f);
        drawRect(target, p.x - 2.5f, pinY, 5.0f, 10.0f, PIN_COLOR);
    }

    // 2. Dark housing spanning across center groove
    Vector2f tl = board.holePos(firstCol, ROW_E, boardIdx);
    Vector2f br = board.holePos(firstCol + 4, ROW_F, boardIdx);
    float left = tl.x - 10.0f;
    float right = br.x + 10.0f;
    float top = tl.y + 4.0f;
    float bottom = br.y - 4.0f;
    float w = right - left;
    float h = bottom - top;

    drawRectOutline(target, left, top, w, h, Color(28, 30, 36), Color(18, 20, 24), 1.5f);

    // 3. Draw 7 segments (a..g) + decimal point (dp)
    float cx = (left + right) * 0.5f - 2.0f;
    float cy = (top + bottom) * 0.5f;
    float segW = 22.0f;
    float segH = 14.0f;
    float t = 3.5f;

    Color offColor(55, 32, 32);
    auto segCol = [&](int bit) {
        return (segments & (1 << bit)) ? onColor : offColor;
    };

    // a (top horizontal)
    drawRect(target, cx - segW * 0.5f + 2.0f, cy - segH - t * 0.5f, segW - 4.0f, t, segCol(0));
    // b (top-right vertical)
    drawRect(target, cx + segW * 0.5f - t * 0.5f, cy - segH + 1.0f, t, segH - 2.0f, segCol(1));
    // c (bottom-right vertical)
    drawRect(target, cx + segW * 0.5f - t * 0.5f, cy + 1.0f, t, segH - 2.0f, segCol(2));
    // d (bottom horizontal)
    drawRect(target, cx - segW * 0.5f + 2.0f, cy + segH - t * 0.5f, segW - 4.0f, t, segCol(3));
    // e (bottom-left vertical)
    drawRect(target, cx - segW * 0.5f - t * 0.5f, cy + 1.0f, t, segH - 2.0f, segCol(4));
    // f (top-left vertical)
    drawRect(target, cx - segW * 0.5f - t * 0.5f, cy - segH + 1.0f, t, segH - 2.0f, segCol(5));
    // g (middle horizontal)
    drawRect(target, cx - segW * 0.5f + 2.0f, cy - t * 0.5f, segW - 4.0f, t, segCol(6));
    // dp (decimal point)
    drawCircle(target, cx + segW * 0.5f + 7.0f, cy + segH, 2.2f, segCol(7));
}

// ============================================================================
// 2. BuzzerView
// ============================================================================
BuzzerView::BuzzerView(BreadboardView& b, Font& f, int column, int rowIndex,
                       bool isActive, int boardIndex)
    : board(b), font(f), col(column), row(rowIndex), active(isActive), boardIdx(boardIndex) {}

Vector2f BuzzerView::plusPinPos() const {
    return board.holePos(col, row, boardIdx);
}

Vector2f BuzzerView::minusPinPos() const {
    return board.holePos(col + 2, row, boardIdx);
}

Vector2f BuzzerView::centerPos() const {
    Vector2f p = plusPinPos();
    Vector2f m = minusPinPos();
    return {(p.x + m.x) * 0.5f, p.y};
}

bool BuzzerView::contains(Vector2f point) const {
    Vector2f c = centerPos();
    float dx = point.x - c.x;
    float dy = point.y - c.y;
    return (dx * dx + dy * dy) <= 18.0f * 18.0f;
}

void BuzzerView::draw(RenderTarget& target) {
    Vector2f p = plusPinPos();
    Vector2f m = minusPinPos();
    Vector2f c = centerPos();

    // Two legs
    drawRect(target, p.x - 2.0f, p.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);
    drawRect(target, m.x - 2.0f, m.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);

    // Sound ring when active
    if (active) {
        drawCircle(target, c.x, c.y, 19.0f, Color(245, 190, 60, 75));
    }

    // Black cylindrical piezo housing
    drawCircle(target, c.x, c.y, 15.0f, Color(34, 36, 42));
    drawCircle(target, c.x, c.y, 12.0f, Color(46, 49, 56));
    drawCircle(target, c.x, c.y, 4.0f, active ? Color(245, 190, 60) : Color(24, 26, 30));

    // Polarity '+' mark on left
    drawText(target, font, "+", 10, Color(210, 215, 225), c.x - 7.0f, c.y - 6.0f);
    drawText(target, font, active ? "BEEP" : "BZ", 8, Color(40, 44, 52), c.x, c.y - 22.0f);
}
