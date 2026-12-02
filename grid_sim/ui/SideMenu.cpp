#include "grid_sim/ui/SideMenu.hpp"
#include "grid_sim/ui/DrawHelpers.hpp"

// Initializes the left component palette panel at (x, y) with given width/height and builds its 2-column menu.
SideMenu::SideMenu(float x, float y, float width, float height)
    : panelBounds({x, y}, {width, height}),
      hasSelection(false),
      selectedKind(ComponentKind::PushButton) {
    buildLayout();
}

// Populates the 2-column categorized palette (INPUTS, LOGIC GATES, 14-PIN DIP ICs, OUTPUTS)
// and computes exact clickable sf::FloatRect bounds for all 22 components.
void SideMenu::buildLayout() {
    items.clear();
    float x = panelBounds.position.x + 10.0f;
    float fullW = panelBounds.size.x - 20.0f;
    float colGap = 6.0f;
    float halfW = (fullW - colGap) * 0.5f;
    float y = panelBounds.position.y + 10.0f;

    // Top button to switch back to pure Select / Wire mode (no placement)
    pointerModeBtn = sf::FloatRect({x, y}, {fullW, 28.0f});
    y += 36.0f;

    auto addHeader = [&](const std::string& title) {
        MenuItem h;
        h.isHeader = true;
        h.label = title;
        h.kind = ComponentKind::PushButton;
        h.bounds = sf::FloatRect({x, y}, {fullW, 16.0f});
        items.push_back(h);
        y += 18.0f;
    };

    auto addGrid = [&](const std::vector<ComponentKind>& kinds) {
        for (std::size_t i = 0; i < kinds.size(); ++i) {
            int col = static_cast<int>(i % 2);
            float bx = x + col * (halfW + colGap);
            MenuItem item;
            item.isHeader = false;
            item.label = ComponentFactory::displayName(kinds[i]);
            item.kind = kinds[i];
            item.bounds = sf::FloatRect({bx, y}, {halfW, 23.0f});
            items.push_back(item);
            if (col == 1 || i + 1 == kinds.size()) {
                y += 26.0f;
            }
        }
        y += 4.0f;
    };

    addHeader("INPUTS");
    addGrid({
        ComponentKind::PushButton, ComponentKind::ToggleSwitch,
        ComponentKind::Clock1Hz
    });

    addHeader("LOGIC GATES");
    addGrid({
        ComponentKind::AndGate,  ComponentKind::OrGate,
        ComponentKind::NotGate,  ComponentKind::NandGate,
        ComponentKind::NorGate,  ComponentKind::XorGate,
        ComponentKind::XnorGate
    });

    addHeader("14-PIN DIP ICs");
    addGrid({
        ComponentKind::IC7408,  ComponentKind::IC7432,
        ComponentKind::IC7404,  ComponentKind::IC7400,
        ComponentKind::IC7402,  ComponentKind::IC7486,
        ComponentKind::IC74266
    });

    addHeader("MODULES");
    addGrid({
        ComponentKind::Mux2to1, ComponentKind::Demux1to2,
        ComponentKind::ShiftRegister4
    });

    addHeader("OUTPUTS");
    addGrid({
        ComponentKind::RedLED,     ComponentKind::GreenLED,
        ComponentKind::BlueLED,    ComponentKind::YellowLED,
        ComponentKind::LogicProbe, ComponentKind::SevenSegment
    });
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

// Draws the left menu panel, Select/Wire button, 2-column component buttons, and 5-wire-color legend.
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
            drawCenteredText(window, font, item.label, 11, sf::Color(232, 236, 245),
                             item.bounds.position.x + item.bounds.size.x * 0.5f,
                             item.bounds.position.y + item.bounds.size.y * 0.5f);
        }
    }

    // Compact 5-color wire cycle legend at bottom of left panel
    float legY = panelBounds.position.y + panelBounds.size.y - 46.0f;
    float legX = panelBounds.position.x + 12.0f;
    drawLeftText(window, font, "WIRE COLORS (AUTO-CYCLE):", 10, sf::Color(145, 160, 185), legX, legY);

    const sf::Color wirePalette[5] = {
        sf::Color(70, 210, 255),  // Cyan
        sf::Color(255, 165, 55),  // Orange
        sf::Color(235, 105, 225), // Magenta
        sf::Color(110, 235, 95),  // Lime
        sf::Color(250, 230, 75)   // Yellow
    };
    for (int i = 0; i < 5; ++i) {
        sf::FloatRect swatch({legX + i * 38.0f, legY + 14.0f}, {32.0f, 12.0f});
        drawBox(window, swatch, wirePalette[i], sf::Color(220, 225, 235), 1.0f);
    }
}
