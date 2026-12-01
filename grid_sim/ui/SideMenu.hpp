#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include "grid_sim/model/ComponentFactory.hpp"

struct MenuItem {
    bool isHeader;
    std::string label;
    ComponentKind kind;
    sf::FloatRect bounds;
};

// Left-hand component palette with categories and sub-categories.
// Single Responsibility: renders menu & reports which ComponentKind is selected.
class SideMenu {
private:
    sf::FloatRect panelBounds;
    sf::FloatRect pointerModeBtn;
    std::vector<MenuItem> items;

    bool hasSelection;
    ComponentKind selectedKind;

    void buildLayout();

public:
    SideMenu(float x, float y, float width, float height);

    bool handleClick(sf::Vector2f mousePos);
    void clearSelection();

    bool hasSelectedComponent() const;
    ComponentKind getSelectedKind() const;

    void draw(sf::RenderWindow& window, const sf::Font& font) const;
};
