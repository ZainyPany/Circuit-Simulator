#include "ICView.hpp"
#include "Draw.hpp"
#include "Theme.hpp"

string icLabel(ICModel model) {
    switch (model) {
        case ICModel::AND_7408:        return "7408 AND";
        case ICModel::OR_7432:         return "7432 OR";
        case ICModel::NOT_7404:        return "7404 NOT";
        case ICModel::NAND_7400:       return "7400 NAND";
        case ICModel::NOR_7402:        return "7402 NOR";
        case ICModel::XOR_7486:        return "7486 XOR";
        case ICModel::XNOR_74266:      return "74266 XNOR";
        case ICModel::ADDER_7483:      return "7483 ADD4";
        case ICModel::COMPARATOR_7485: return "7485 CMP4";
        case ICModel::BCD_7SEG_7447:   return "7447 BCD7";
        case ICModel::DECODER_74138:   return "74138 DEC";
        case ICModel::ENCODER_74148:   return "74148 ENC";
        case ICModel::MUX_74151:       return "74151 MUX";
    }
    return "IC";
}

int icPinCount(ICModel model) {
    switch (model) {
        case ICModel::AND_7408:
        case ICModel::OR_7432:
        case ICModel::NOT_7404:
        case ICModel::NAND_7400:
        case ICModel::NOR_7402:
        case ICModel::XOR_7486:
        case ICModel::XNOR_74266:
            return 14;
        default:
            return 16;
    }
}

ICView::ICView(BreadboardView& b, Font& f, int col, string text, int pinCount, int boardIndex)
    : board(b), font(f), firstCol(col), label(text), pins(pinCount), boardIdx(boardIndex) {}

ICView::ICView(BreadboardView& b, Font& f, int col, ICModel model, int boardIndex)
    : board(b), font(f), firstCol(col), label(icLabel(model)), pins(icPinCount(model)), boardIdx(boardIndex) {}

Vector2f ICView::pinPos(int pin) const {
    int pinsPerSide = pins / 2;
    if (pin <= pinsPerSide) {
        return board.holePos(firstCol + pin - 1, ROW_F, boardIdx);
    }
    return board.holePos(firstCol + pins - pin, ROW_E, boardIdx);
}

void ICView::draw(RenderTarget& target) {
    int pinsPerSide = pins / 2;

    // 1. Draw metal pins and pin numbers
    for (int pin = 1; pin <= pins; pin++) {
        Vector2f p = pinPos(pin);
        bool onTop = (pin > pinsPerSide);

        float pinY = onTop ? (p.y - PIN_OVERSHOOT) : (p.y + PIN_OVERSHOOT - PIN_HEIGHT);
        drawRect(target, p.x - PIN_WIDTH / 2.0f, pinY, PIN_WIDTH, PIN_HEIGHT, PIN_COLOR);

        float numberY = onTop ? (p.y - NUMBER_OFFSET) : (p.y + NUMBER_OFFSET);
        drawText(target, font, to_string(pin), NUMBER_SIZE, NUMBER_COLOR, p.x, numberY);
    }

    // 2. Draw chip body spanning across the center divider
    float top = pinPos(pins).y + GAP_MARGIN;
    float bottom = pinPos(1).y - GAP_MARGIN;
    float left = pinPos(1).x - CHIP_OVERHANG;
    float right = pinPos(pinsPerSide).x + CHIP_OVERHANG;
    float midY = (top + bottom) / 2.0f;

    drawRectOutline(target, left, top, right - left, bottom - top, CHIP_COLOR, Color(28, 30, 36), 1.0f);

    // 3. Draw DIP U-notch on the left edge + pin 1 orientation dot
    drawCircle(target, left, midY, 5.0f, GAP_COLOR);
    drawCircle(target, left + DOT_INSET_X, pinPos(1).y - DOT_INSET_Y, DOT_RADIUS, DOT_COLOR);

    // 4. Draw chip label centered on body
    drawText(target, font, label, LABEL_SIZE, LABEL_COLOR,
             (left + right) / 2.0f + LABEL_SHIFT, midY);
}
