#pragma once
#include <SFML/Graphics.hpp>
#include "BreadboardView.hpp"
using namespace sf;

enum class LEDColor { Red, Green, Yellow, Blue, White };

class LEDView {
    BreadboardView& board;
    int col;
    int row;
    LEDColor color;
    bool lit;
    int boardIdx;

public:
    LEDView(BreadboardView& b, int column, int rowIndex, LEDColor ledColor,
            bool isOn = false, int boardIndex = 0);

    Vector2f anodePos() const;
    Vector2f cathodePos() const;
    void setOn(bool isOn);
    bool isOn() const { return lit; }
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};
