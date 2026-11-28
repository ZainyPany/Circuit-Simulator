#pragma once
#include <SFML/Graphics.hpp>
using namespace sf;

enum class BreadboardSize {
    Mini,   // 17 cols, no power rails
    Half,   // 30 cols, top & bottom power rails
    Full,   // 40 cols, top & bottom power rails
    Double  // 2 stacked Full breadboards
};

class BreadboardView {
    Vector2f origin;
    BreadboardSize size;
    int columns;
    bool rails;

    float singleBoardWidth() const;
    float singleBoardHeight() const;
    Vector2f boardOrigin(int boardIndex) const;

public:
    BreadboardView(Vector2f position, BreadboardSize boardSize = BreadboardSize::Full);

    Vector2f holePos(int col, int row, int boardIndex = 0) const;
    Vector2f railPos(int col, int rail, int boardIndex = 0) const;

    BreadboardSize getSize() const { return size; }
    int getColumns() const { return columns; }
    bool hasRails() const { return rails; }
    int getBoardCount() const { return (size == BreadboardSize::Double) ? 2 : 1; }
    float getWidth() const;
    float getHeight() const;

    void draw(RenderTarget& target);
};
