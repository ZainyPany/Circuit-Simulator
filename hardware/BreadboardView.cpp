#include "BreadboardView.hpp"
#include "Draw.hpp"
#include "Theme.hpp"

static const float DOUBLE_BOARD_GAP = 16.0f;
static const float MINI_Y_SHIFT = 50.0f; // Remove top rail space on Mini board

static void drawHole(RenderTarget& target, Vector2f p) {
    drawRect(target, p.x - HOLE_SIZE / 2.0f, p.y - HOLE_SIZE / 2.0f, HOLE_SIZE, HOLE_SIZE, HOLE_COLOR);
}

static void drawSign(RenderTarget& target, float x, float y, bool plus, Color color) {
    drawRect(target, x - SIGN_SIZE / 2.0f, y - SIGN_THICKNESS / 2.0f, SIGN_SIZE, SIGN_THICKNESS, color);
    if (plus) {
        drawRect(target, x - SIGN_THICKNESS / 2.0f, y - SIGN_SIZE / 2.0f, SIGN_THICKNESS, SIGN_SIZE, color);
    }
}

BreadboardView::BreadboardView(Vector2f position, BreadboardSize boardSize)
    : origin(position), size(boardSize) {
    if (size == BreadboardSize::Mini) {
        columns = 17;
        rails = false;
    } else if (size == BreadboardSize::Half) {
        columns = 30;
        rails = true;
    } else {
        columns = COLUMNS; // 40 cols for Full & Double
        rails = true;
    }
}

float BreadboardView::singleBoardWidth() const {
    if (columns == COLUMNS) return BOARD_WIDTH;
    return LEFT_MARGIN * 2.0f + (columns - 1) * PITCH;
}

float BreadboardView::singleBoardHeight() const {
    if (!rails) {
        // Compact height for Mini breadboard (no top/bottom power rails)
        return BOARD_HEIGHT - 2.0f * MINI_Y_SHIFT;
    }
    return BOARD_HEIGHT;
}

Vector2f BreadboardView::boardOrigin(int boardIndex) const {
    if (size != BreadboardSize::Double || boardIndex <= 0) {
        return origin;
    }
    return {origin.x, origin.y + singleBoardHeight() + DOUBLE_BOARD_GAP};
}

float BreadboardView::getWidth() const {
    return singleBoardWidth();
}

float BreadboardView::getHeight() const {
    if (size == BreadboardSize::Double) {
        return singleBoardHeight() * 2.0f + DOUBLE_BOARD_GAP;
    }
    return singleBoardHeight();
}

Vector2f BreadboardView::holePos(int col, int row, int boardIndex) const {
    Vector2f base = boardOrigin(boardIndex);
    float y = FIRST_ROW_Y + row * PITCH;
    if (row >= ROW_F) {
        y = SECOND_HALF_Y + (row - ROW_F) * PITCH;
    }
    if (!rails) {
        y -= MINI_Y_SHIFT;
    }
    return {base.x + LEFT_MARGIN + col * PITCH, base.y + y};
}

Vector2f BreadboardView::railPos(int col, int rail, int boardIndex) const {
    Vector2f base = boardOrigin(boardIndex);
    return {base.x + LEFT_MARGIN + col * PITCH, base.y + RAIL_Y[rail]};
}

void BreadboardView::draw(RenderTarget& target) {
    float w = singleBoardWidth();
    float h = singleBoardHeight();
    int count = getBoardCount();

    for (int b = 0; b < count; b++) {
        Vector2f base = boardOrigin(b);

        // 1. Breadboard body with subtle border
        drawRectOutline(target, base.x, base.y, w, h, BOARD_COLOR, Color(195, 198, 206), 1.5f);

        // 2. Center divider groove between row E and row F
        float gapTop = holePos(0, ROW_E, b).y + GAP_MARGIN;
        float gapBottom = holePos(0, ROW_F, b).y - GAP_MARGIN;
        drawRect(target, base.x + 1.5f, gapTop, w - 3.0f, gapBottom - gapTop, GAP_COLOR);

        // 3. Power rail stripes and +/- signs (Half, Full, Double)
        if (rails) {
            float railLineLen = w - 2.0f * RAIL_LINE_MARGIN;
            for (int i = 0; i < 4; i++) {
                Color color = (i % 2 == 0) ? RAIL_RED : RAIL_BLUE;
                drawRect(target, base.x + RAIL_LINE_MARGIN, base.y + RAIL_LINE_Y[i],
                         railLineLen, RAIL_LINE_THICKNESS, color);
            }

            for (int rail = TOP_PLUS; rail <= BOTTOM_MINUS; rail++) {
                bool plus = (rail == TOP_PLUS || rail == BOTTOM_PLUS);
                Color color = plus ? RAIL_RED : RAIL_BLUE;
                float y = base.y + RAIL_Y[rail];
                drawSign(target, base.x + SIGN_X, y, plus, color);
                drawSign(target, base.x + w - SIGN_X, y, plus, color);
            }
        }

        // 4. Tie-point holes
        for (int col = 0; col < columns; col++) {
            for (int row = ROW_A; row <= ROW_J; row++) {
                drawHole(target, holePos(col, row, b));
            }

            if (rails) {
                bool gapBetweenGroups = (col % RAIL_GROUP == RAIL_GROUP - 1);
                if (!gapBetweenGroups) {
                    for (int rail = TOP_PLUS; rail <= BOTTOM_MINUS; rail++) {
                        drawHole(target, railPos(col, rail, b));
                    }
                }
            }
        }
    }
}
