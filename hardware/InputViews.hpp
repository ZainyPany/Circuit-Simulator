#pragma once
#include <string>
#include <vector>
#include <SFML/Graphics.hpp>
#include "hardware/BreadboardView.hpp"
using namespace std;
using namespace sf;

// 1. Toggle Switch (metal bat-handle toggle switch, ON/OFF)
class ToggleSwitchView {
    BreadboardView& board;
    Font& font;
    int col;
    int row;
    string label;
    bool on;
    int boardIdx;

    Vector2f centerPos() const;

public:
    ToggleSwitchView(BreadboardView& b, Font& f, int column, int rowIndex,
                     const string& text = "SW", bool isOn = false, int boardIndex = 0);

    void setOn(bool isOn) { on = isOn; }
    bool isOn() const { return on; }
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};

// 2. Switch (2-terminal slide switch)
class SlideSwitchView {
    BreadboardView& board;
    Font& font;
    int col;
    int row;
    string label;
    bool on;
    int boardIdx;

    Vector2f centerPos() const;

public:
    SlideSwitchView(BreadboardView& b, Font& f, int column, int rowIndex,
                    const string& text = "SW2", bool isOn = false, int boardIndex = 0);

    void setOn(bool isOn) { on = isOn; }
    bool isOn() const { return on; }
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};

// 3. Clock Generator Module (square-wave icon + state LED)
class ClockView {
    BreadboardView& board;
    Font& font;
    int col;
    int row;
    string label;
    bool high;
    int boardIdx;

    Vector2f centerPos() const;

public:
    ClockView(BreadboardView& b, Font& f, int column, int rowIndex,
              const string& text = "CLK", bool isHigh = false, int boardIndex = 0);

    void setHigh(bool isHigh) { high = isHigh; }
    bool isHigh() const { return high; }
    bool contains(Vector2f point) const;
    void draw(RenderTarget& target);
};

// 4. DIP Switch (4-bit or 8-bit)
class DipSwitchView {
    BreadboardView& board;
    Font& font;
    int firstCol;
    int bits; // 4 or 8
    vector<bool> states;
    int boardIdx;

    FloatRect bitRect(int index) const;

public:
    DipSwitchView(BreadboardView& b, Font& f, int col, int bitCount = 4, int boardIndex = 0);

    int getBitCount() const { return bits; }
    void setBit(int index, bool value);
    bool getBit(int index) const;
    void toggleBit(int index);
    bool containsBit(Vector2f point, int& outIndex) const;
    void draw(RenderTarget& target);
};

// 5. Keypad (4x4 Matrix)
class KeypadView {
    Vector2f origin;
    Font& font;
    int pressedRow;
    int pressedCol;

    FloatRect keyRect(int r, int c) const;

public:
    KeypadView(Vector2f position, Font& f);

    void setPressedKey(int r, int c);
    void clearPressedKey();
    char hitTest(Vector2f point, int* outRow = nullptr, int* outCol = nullptr) const;
    Vector2f pinPos(int index) const; // 0..7 (4 rows + 4 cols)
    void draw(RenderTarget& target);
};
