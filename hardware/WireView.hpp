#pragma once
#include <string>
#include <SFML/Graphics.hpp>
using namespace std;
using namespace sf;

// Basic wire colors: RGB + Black + White
enum class WireColor { Red, Green, Blue, Black, White };

Color wireSfmlColor(WireColor c);
string wireColorName(WireColor c);

class WireView {
    Vector2f start;
    Vector2f end;
    Color color;

public:
    WireView(Vector2f from, Vector2f to, Color wireColor);
    WireView(Vector2f from, Vector2f to, WireColor wireColor);

    void draw(RenderTarget& target);
};
