#include "hardware/InputViews.hpp"
#include "hardware/Draw.hpp"
#include "hardware/Theme.hpp"

// ============================================================================
// 1. ToggleSwitchView
// ============================================================================
ToggleSwitchView::ToggleSwitchView(BreadboardView& b, Font& f, int column, int rowIndex,
                                   const string& text, bool isOn, int boardIndex)
    : board(b), font(f), col(column), row(rowIndex), label(text), on(isOn), boardIdx(boardIndex) {}

Vector2f ToggleSwitchView::centerPos() const {
    Vector2f l = board.holePos(col, row, boardIdx);
    Vector2f r = board.holePos(col + 2, row, boardIdx);
    return {(l.x + r.x) * 0.5f, l.y};
}

bool ToggleSwitchView::contains(Vector2f point) const {
    Vector2f c = centerPos();
    FloatRect box({c.x - 16.0f, c.y - 16.0f}, {32.0f, 32.0f});
    return box.contains(point);
}

void ToggleSwitchView::draw(RenderTarget& target) {
    Vector2f c = centerPos();

    // 3 pins (left, center, right)
    for (int i = 0; i < 3; i++) {
        Vector2f p = board.holePos(col + i, row, boardIdx);
        drawRect(target, p.x - 2.0f, p.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);
    }

    // Blue/metallic housing
    drawRectOutline(target, c.x - 14.0f, c.y - 11.0f, 28.0f, 22.0f,
                    Color(42, 92, 168), Color(25, 45, 85), 1.5f);
    drawCircle(target, c.x, c.y, 7.0f, Color(185, 190, 198));

    // Toggle lever (tilts right when ON, left when OFF)
    float leverX = on ? (c.x + 7.0f) : (c.x - 7.0f);
    drawLine(target, c, {leverX, c.y}, 4.5f, Color(230, 234, 240));
    drawCircle(target, leverX, c.y, 4.0f, on ? Color(80, 220, 110) : Color(195, 70, 70));

    drawText(target, font, label, 9, Color(40, 44, 52), c.x, c.y - 20.0f);
}

// ============================================================================
// 2. SlideSwitchView (2-terminal)
// ============================================================================
SlideSwitchView::SlideSwitchView(BreadboardView& b, Font& f, int column, int rowIndex,
                                 const string& text, bool isOn, int boardIndex)
    : board(b), font(f), col(column), row(rowIndex), label(text), on(isOn), boardIdx(boardIndex) {}

Vector2f SlideSwitchView::centerPos() const {
    Vector2f l = board.holePos(col, row, boardIdx);
    Vector2f r = board.holePos(col + 1, row, boardIdx);
    return {(l.x + r.x) * 0.5f, l.y};
}

bool SlideSwitchView::contains(Vector2f point) const {
    Vector2f c = centerPos();
    FloatRect box({c.x - 16.0f, c.y - 12.0f}, {32.0f, 24.0f});
    return box.contains(point);
}

void SlideSwitchView::draw(RenderTarget& target) {
    Vector2f l = board.holePos(col, row, boardIdx);
    Vector2f r = board.holePos(col + 1, row, boardIdx);
    Vector2f c = centerPos();

    // 2 terminal pins
    drawRect(target, l.x - 2.0f, l.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);
    drawRect(target, r.x - 2.0f, r.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);

    // Outer metallic frame + dark track
    drawRectOutline(target, c.x - 14.0f, c.y - 8.0f, 28.0f, 16.0f,
                    Color(170, 175, 185), Color(70, 74, 82), 1.5f);
    drawRect(target, c.x - 10.0f, c.y - 4.0f, 20.0f, 8.0f, Color(35, 38, 45));

    // Sliding knob
    float knobX = on ? (c.x + 1.0f) : (c.x - 9.0f);
    drawRect(target, knobX, c.y - 4.0f, 8.0f, 8.0f, on ? Color(80, 220, 110) : Color(210, 80, 80));

    drawText(target, font, label, 9, Color(40, 44, 52), c.x, c.y - 17.0f);
}

// ============================================================================
// 3. ClockView
// ============================================================================
ClockView::ClockView(BreadboardView& b, Font& f, int column, int rowIndex,
                     const string& text, bool isHigh, int boardIndex)
    : board(b), font(f), col(column), row(rowIndex), label(text), high(isHigh), boardIdx(boardIndex) {}

Vector2f ClockView::centerPos() const {
    Vector2f l = board.holePos(col, row, boardIdx);
    Vector2f r = board.holePos(col + 1, row, boardIdx);
    return {(l.x + r.x) * 0.5f, l.y};
}

bool ClockView::contains(Vector2f point) const {
    Vector2f c = centerPos();
    FloatRect box({c.x - 16.0f, c.y - 14.0f}, {32.0f, 28.0f});
    return box.contains(point);
}

void ClockView::draw(RenderTarget& target) {
    Vector2f l = board.holePos(col, row, boardIdx);
    Vector2f r = board.holePos(col + 1, row, boardIdx);
    Vector2f c = centerPos();

    drawRect(target, l.x - 2.0f, l.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);
    drawRect(target, r.x - 2.0f, r.y - 6.0f, 4.0f, 12.0f, PIN_COLOR);

    // Module body
    drawRectOutline(target, c.x - 15.0f, c.y - 12.0f, 30.0f, 24.0f,
                    Color(42, 46, 56), Color(25, 28, 35), 1.5f);

    // Simple square-wave glyph
    Color waveColor = high ? Color(90, 235, 130) : Color(150, 160, 175);
    drawLine(target, {c.x - 10.0f, c.y + 4.0f}, {c.x - 5.0f, c.y + 4.0f}, 2.0f, waveColor);
    drawLine(target, {c.x - 5.0f, c.y + 4.0f}, {c.x - 5.0f, c.y - 4.0f}, 2.0f, waveColor);
    drawLine(target, {c.x - 5.0f, c.y - 4.0f}, {c.x + 2.0f, c.y - 4.0f}, 2.0f, waveColor);
    drawLine(target, {c.x + 2.0f, c.y - 4.0f}, {c.x + 2.0f, c.y + 4.0f}, 2.0f, waveColor);
    drawLine(target, {c.x + 2.0f, c.y + 4.0f}, {c.x + 7.0f, c.y + 4.0f}, 2.0f, waveColor);

    // Pulse LED dot
    drawCircle(target, c.x + 10.0f, c.y - 6.0f, 3.0f, high ? LED_GREEN_ON : LED_GREEN_OFF);
    drawText(target, font, label, 9, Color(40, 44, 52), c.x, c.y - 20.0f);
}

// ============================================================================
// 4. DipSwitchView (4-bit or 8-bit)
// ============================================================================
DipSwitchView::DipSwitchView(BreadboardView& b, Font& f, int col, int bitCount, int boardIndex)
    : board(b), font(f), firstCol(col), bits(bitCount), states(bitCount, false), boardIdx(boardIndex) {}

void DipSwitchView::setBit(int index, bool value) {
    if (index >= 0 && index < bits) states[index] = value;
}

bool DipSwitchView::getBit(int index) const {
    if (index >= 0 && index < bits) return states[index];
    return false;
}

void DipSwitchView::toggleBit(int index) {
    if (index >= 0 && index < bits) states[index] = !states[index];
}

FloatRect DipSwitchView::bitRect(int index) const {
    Vector2f topP = board.holePos(firstCol + index, ROW_E, boardIdx);
    Vector2f botP = board.holePos(firstCol + index, ROW_F, boardIdx);
    float midY = (topP.y + botP.y) * 0.5f;
    return FloatRect({topP.x - 5.0f, midY - 12.0f}, {10.0f, 24.0f});
}

bool DipSwitchView::containsBit(Vector2f point, int& outIndex) const {
    for (int i = 0; i < bits; i++) {
        if (bitRect(i).contains(point)) {
            outIndex = i;
            return true;
        }
    }
    return false;
}

void DipSwitchView::draw(RenderTarget& target) {
    Vector2f firstTop = board.holePos(firstCol, ROW_E, boardIdx);
    Vector2f firstBot = board.holePos(firstCol, ROW_F, boardIdx);
    Vector2f lastTop = board.holePos(firstCol + bits - 1, ROW_E, boardIdx);

    // Pins along row E and row F
    for (int i = 0; i < bits; i++) {
        Vector2f pt = board.holePos(firstCol + i, ROW_E, boardIdx);
        Vector2f pb = board.holePos(firstCol + i, ROW_F, boardIdx);
        drawRect(target, pt.x - 2.5f, pt.y - 1.0f, 5.0f, 9.0f, PIN_COLOR);
        drawRect(target, pb.x - 2.5f, pb.y - 8.0f, 5.0f, 9.0f, PIN_COLOR);
    }

    // Red DIP housing
    float left = firstTop.x - 9.0f;
    float right = lastTop.x + 9.0f;
    float top = firstTop.y + GAP_MARGIN;
    float bottom = firstBot.y - GAP_MARGIN;
    drawRectOutline(target, left, top, right - left, bottom - top,
                    Color(195, 45, 45), Color(120, 25, 25), 1.5f);

    // Individual slide switches
    for (int i = 0; i < bits; i++) {
        FloatRect r = bitRect(i);
        drawRect(target, r.position.x + 1.5f, r.position.y + 3.0f, r.size.x - 3.0f, r.size.y - 6.0f,
                 Color(50, 20, 20));
        float sliderY = states[i] ? (r.position.y + 3.5f) : (r.position.y + r.size.y - 11.5f);
        drawRect(target, r.position.x + 2.0f, sliderY, r.size.x - 4.0f, 8.0f, Color(242, 244, 248));
        drawText(target, font, to_string(i + 1), 8, Color(245, 245, 245),
                 r.position.x + r.size.x * 0.5f, bottom - 5.0f);
    }
}

// ============================================================================
// 5. KeypadView (4x4 Matrix)
// ============================================================================
static const char KEYPAD_CHARS[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

KeypadView::KeypadView(Vector2f position, Font& f)
    : origin(position), font(f), pressedRow(-1), pressedCol(-1) {}

void KeypadView::setPressedKey(int r, int c) {
    pressedRow = r;
    pressedCol = c;
}

void KeypadView::clearPressedKey() {
    pressedRow = -1;
    pressedCol = -1;
}

FloatRect KeypadView::keyRect(int r, int c) const {
    float keySize = 26.0f;
    float gap = 5.0f;
    float x = origin.x + 10.0f + c * (keySize + gap);
    float y = origin.y + 10.0f + r * (keySize + gap);
    return FloatRect({x, y}, {keySize, keySize});
}

char KeypadView::hitTest(Vector2f point, int* outRow, int* outCol) const {
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            if (keyRect(r, c).contains(point)) {
                if (outRow) *outRow = r;
                if (outCol) *outCol = c;
                return KEYPAD_CHARS[r][c];
            }
        }
    }
    return '\0';
}

Vector2f KeypadView::pinPos(int index) const {
    float startX = origin.x + 17.0f;
    return {startX + index * 14.0f, origin.y + 144.0f};
}

void KeypadView::draw(RenderTarget& target) {
    float width = 138.0f;
    float height = 140.0f;

    // Keypad backing plate
    drawRectOutline(target, origin.x, origin.y, width, height,
                    Color(38, 42, 52), Color(22, 25, 32), 1.5f);

    // 4x4 keys
    for (int r = 0; r < 4; r++) {
        for (int c = 0; c < 4; c++) {
            FloatRect kr = keyRect(r, c);
            bool isDown = (r == pressedRow && c == pressedCol);
            bool isAlpha = (c == 3);
            Color fill = isDown ? Color(240, 160, 50)
                                : (isAlpha ? Color(58, 72, 105) : Color(62, 66, 78));
            drawRectOutline(target, kr.position.x, kr.position.y, kr.size.x, kr.size.y,
                            fill, Color(30, 33, 40), 1.0f);

            string s(1, KEYPAD_CHARS[r][c]);
            drawText(target, font, s, 11, isDown ? Color(25, 25, 25) : Color(235, 238, 245),
                     kr.position.x + kr.size.x * 0.5f, kr.position.y + kr.size.y * 0.5f);
        }
    }

    // 8 bottom header pins (R1-R4, C1-C4)
    for (int i = 0; i < 8; i++) {
        Vector2f p = pinPos(i);
        drawRect(target, p.x - 2.0f, origin.y + height, 4.0f, 8.0f, PIN_COLOR);
        drawCircle(target, p.x, p.y + 4.0f, 2.5f, Color(210, 185, 95));
    }
}
