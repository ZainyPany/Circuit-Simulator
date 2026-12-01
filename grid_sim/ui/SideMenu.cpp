#include "grid_sim/ui/SideMenu.hpp"
#include "grid_sim/ui/DrawHelpers.hpp"

// Initializes the left component palette panel at (x, y) with given width/height and builds its button list.
SideMenu::SideMenu(float x, float y, float width, float height)
    : panelBounds({x, y}, {width, height}),
      hasSelection(false),
      selectedKind(ComponentKind::PushButton) {
    buildLayout();
}

// Populates the vertical list of category headers (INPUTS, LOGIC GATES, 14-PIN DIP ICs, OUTPUTS)
// and computes exact clickable sf::FloatRect bounds for every sub-item.
void SideMenu::buildLayout() {
    items.clear();
    float x = panelBounds.position.x + 12.0f;
    float w = panelBounds.size.x - 24.0f;
    float y = panelBounds.position.y + 12.0f;

    // Top button to switch back to pure Select / Wire mode (no placement)
    pointerModeBtn = sf::FloatRect({x, y}, {w, 30.0f});
    y += 40.0f;

    auto addHeader = [&](const std::string& title) {
        MenuItem h;
        h.isHeader = true;
        h.label = title;
        h.kind = ComponentKind::PushButton;
        h.bounds = sf::FloatRect({x, y}, {w, 20.0f});
        items.push_back(h);
        y += 23.0f;
    };

    auto addItem = [&](ComponentKind kind) {
        MenuItem item;
        item.isHeader = false;
        item.label = ComponentFactory::displayName(kind);
        item.kind = kind;
        item.bounds = sf::FloatRect({x + 6.0f, y}, {w - 6.0f, 27.0f});
        items.push_back(item);
        y += 30.0f;
    };

    addHeader("INPUTS");
    addItem(ComponentKind::PushButton);
    addItem(ComponentKind::ToggleSwitch);
    y += 6.0f;

    addHeader("LOGIC GATES");
    addItem(ComponentKind::AndGate);
    addItem(ComponentKind::OrGate);
    addItem(ComponentKind::NotGate);
    addItem(ComponentKind::XorGate);
    addItem(ComponentKind::NorGate);
    y += 6.0f;

    addHeader("14-PIN DIP ICs");
    addItem(ComponentKind::IC7408);
    addItem(ComponentKind::IC7432);
    addItem(ComponentKind::IC7404);
    addItem(ComponentKind::IC7486);
    addItem(ComponentKind::IC7402);
    y += 6.0f;

    addHeader("OUTPUTS");
    addItem(ComponentKind::RedLED);
    addItem(ComponentKind::GreenLED);
    addItem(ComponentKind::BlueLED);
}

// Handles mouse clicks inside the left menu: toggles placement selection for clicked items
// or switches back to Select/Wire mode. Returns true if the click was inside this panel.
bool SideMenu::handleClick(sf::Vector2f mousePos) {
    if (!panelBounds.contains(mousePos)) return false;

    if (pointerModeBtn.contains(mousePos)) {
        hasSelection = false;
        return true;
    }

    for (std::size_t i = 0; i < items.size(); ++i) {
        if (items[i].isHeader) continue;
        if (items[i].bounds.contains(mousePos)) {
            if (hasSelection && selectedKind == items[i].kind) {
                hasSelection = false; // Click again to deselect
            } else {
                hasSelection = true;
                selectedKind = items[i].kind;
            }
            return true;
        }
    }
    return true;
}

// Exits component placement mode (called on Esc or Right-click).
void SideMenu::clearSelection() {
    hasSelection = false;
}

// Returns true if a component is currently selected for click-to-place on the 5x5 grid.
bool SideMenu::hasSelectedComponent() const {
    return hasSelection;
}

// Returns which ComponentKind is currently selected in the side menu.
ComponentKind SideMenu::getSelectedKind() const {
    return selectedKind;
}

// Draws the left menu panel, Select/Wire button, category headers, and highlighted component buttons.
void SideMenu::draw(sf::RenderWindow& window, const sf::Font& font) const {
    drawBox(window, panelBounds, sf::Color(24, 28, 38), sf::Color(48, 54, 70), 1.5f);

    // Select / Wire mode button
    sf::Color ptrFill = !hasSelection ? sf::Color(48, 95, 150) : sf::Color(42, 47, 60);
    sf::Color ptrOut  = !hasSelection ? sf::Color(115, 190, 255) : sf::Color(70, 78, 98);
    drawBox(window, pointerModeBtn, ptrFill, ptrOut, 1.5f);
    drawCenteredText(window, font, "Select / Wire Mode", 12, sf::Color::White,
                     pointerModeBtn.position.x + pointerModeBtn.size.x * 0.5f,
                     pointerModeBtn.position.y + pointerModeBtn.size.y * 0.5f);

    for (std::size_t i = 0; i < items.size(); ++i) {
        const MenuItem& item = items[i];
        if (item.isHeader) {
            drawLeftText(window, font, item.label, 11, sf::Color(135, 175, 225),
                         item.bounds.position.x,
                         item.bounds.position.y + item.bounds.size.y * 0.5f);
        } else {
            bool active = (hasSelection && selectedKind == item.kind);
            sf::Color fill = active ? sf::Color(55, 115, 85) : sf::Color(38, 43, 56);
            sf::Color border = active ? sf::Color(100, 235, 150) : sf::Color(62, 68, 86);
            drawBox(window, item.bounds, fill, border, active ? 2.0f : 1.0f);
            drawLeftText(window, font, item.label, 12, sf::Color(232, 236, 245),
                         item.bounds.position.x + 10.0f,
                         item.bounds.position.y + item.bounds.size.y * 0.5f);
        }
    }
}
