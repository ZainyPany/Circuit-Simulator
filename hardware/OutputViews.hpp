#pragma once
#include <cstdint>
#include <SFML/Graphics.hpp>
#include "hardware/BreadboardView.hpp"
using namespace sf;

// 1. 7-Segment Display (10-pin DIP-style across breadboard center groove)
// Bit mapping for segments: bit0=a, bit1=b, bit2=c, bit3=d, bit4=e, bit5=f, bit6=g, bit7=dp
class SevenSegView {
    BreadboardView& board;
    int firstCol; // occupies 5 columns (10 pins: 5 top, 5 bottom)
    uint8_t segments;
    Color onColor;
    int boardIdx;

public:
    SevenSegView(BreadboardView& b, int col, Color segColor = Color(255, 65, 65),
                 uint8_t initialSegments = 0, int boardIndex = 0);

    void setSegments(uint8_t mask) { segments = mask; }
    uint8_t getSegments() const { return segments; }
    void setDigit(int digit); // 0..9, 10..15 (A..F), -1 (blank)

    Vector2f pinPos(int pin) const; // 1..5 bottom (Row F), 6..10 top (Row E)
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};

// 2. Piezo Buzzer (2-pin round buzzer)
class BuzzerView {
    BreadboardView& board;
    Font& font;
    int col;
    int row;
    bool active;
    int boardIdx;

    Vector2f centerPos() const;

public:
    BuzzerView(BreadboardView& b, Font& f, int column, int rowIndex,
               bool isActive = false, int boardIndex = 0);

    void setActive(bool isActive) { active = isActive; }
    bool isActive() const { return active; }

    Vector2f plusPinPos() const;
    Vector2f minusPinPos() const;
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};
