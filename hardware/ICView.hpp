#pragma once
#include <string>
#include <SFML/Graphics.hpp>
#include "BreadboardView.hpp"
using namespace std;
using namespace sf;

// Basic non-duplicate TTL IC catalog (14-pin and 16-pin DIPs)
enum class ICModel {
    // Basic Logic Gates (14-pin)
    AND_7408,
    OR_7432,
    NOT_7404,
    NAND_7400,
    NOR_7402,
    XOR_7486,
    XNOR_74266,

    // Arithmetic & Comparison (16-pin)
    ADDER_7483,
    COMPARATOR_7485,

    // Basic Decoders, Encoders & MUX (16-pin)
    BCD_7SEG_7447,
    DECODER_74138,
    ENCODER_74148,
    MUX_74151
};

string icLabel(ICModel model);
int icPinCount(ICModel model);

class ICView {
    BreadboardView& board;
    Font& font;
    int firstCol;
    string label;
    int pins;
    int boardIdx;

public:
    ICView(BreadboardView& b, Font& f, int col, string text, int pinCount = 14, int boardIndex = 0);
    ICView(BreadboardView& b, Font& f, int col, ICModel model, int boardIndex = 0);

    Vector2f pinPos(int pin) const;
    void draw(RenderTarget& target);
};
