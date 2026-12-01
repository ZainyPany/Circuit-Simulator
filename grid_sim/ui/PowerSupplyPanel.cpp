#include "grid_sim/ui/PowerSupplyPanel.hpp"
#include "grid_sim/ui/DrawHelpers.hpp"

// Initializes the top-right 4-channel Bench Power Supply UI panel and computes button/terminal coordinates.
PowerSupplyPanel::PowerSupplyPanel(float x, float y, float width, float height)
    : panelBounds({x, y}, {width, height}), gndPinPos(0.0f, 0.0f) {
    buildLayout();
}

// Calculates screen hitboxes for each channel's [-], [+], ON/OFF buttons, output terminal pins, and GND pin.
void PowerSupplyPanel::buildLayout() {
    channelUI.clear();
    float x = panelBounds.position.x;
    float y = panelBounds.position.y + 42.0f;
    float rowH = 52.0f;

    for (int i = 0; i < PowerSupply::CHANNEL_COUNT; ++i) {
        ChannelControlRects r;
        r.pinPos    = sf::Vector2f(x + 12.0f, y + 22.0f);
        r.minusBtn  = sf::FloatRect({x + 76.0f,  y + 9.0f}, {24.0f, 26.0f});
        r.plusBtn   = sf::FloatRect({x + 152.0f, y + 9.0f}, {24.0f, 26.0f});
        r.toggleBtn = sf::FloatRect({x + 184.0f, y + 9.0f}, {58.0f, 26.0f});
        channelUI.push_back(r);
        y += rowH;
    }

    gndPinPos = sf::Vector2f(x + 12.0f, y + 18.0f);
}

// Processes mouse clicks on channel ON/OFF toggles and [-] / [+] 0.5V adjustment buttons.
// Returns true if a control was clicked so SimulatorApp knows to re-simulate.
bool PowerSupplyPanel::handleClick(sf::Vector2f mousePos, PowerSupply& supply) {
    if (!panelBounds.contains(mousePos)) return false;

    for (int i = 0; i < supply.getChannelCount(); ++i) {
        const PowerChannel& ch = supply.getChannel(i);
        const ChannelControlRects& ui = channelUI[static_cast<std::size_t>(i)];

        if (ui.toggleBtn.contains(mousePos)) {
            supply.toggleChannel(i);
            return true;
        }
        if (ch.adjustable && ui.minusBtn.contains(mousePos)) {
            supply.adjustVoltage(i, -0.5f);
            return true;
        }
        if (ch.adjustable && ui.plusBtn.contains(mousePos)) {
            supply.adjustVoltage(i, +0.5f);
            return true;
        }
    }
    return false;
}

// Hit-tests the 4 channel output pins and the shared GND pin (12px radius); returns the clicked Pin* or nullptr.
Pin* PowerSupplyPanel::findPinAt(sf::Vector2f mousePos, const PowerSupply& supply) const {
    for (int i = 0; i < supply.getChannelCount(); ++i) {
        if (distanceBetween(mousePos, channelUI[static_cast<std::size_t>(i)].pinPos) <= 12.0f) {
            return supply.getChannelPin(i);
        }
    }
    if (distanceBetween(mousePos, gndPinPos) <= 12.0f) {
        return supply.getGndPin();
    }
    return nullptr;
}

// Looks up the screen coordinates of `pin` if it belongs to the PowerSupply (used by GridRenderer for wire routing).
bool PowerSupplyPanel::getPinPosition(const Pin* pin, const PowerSupply& supply, sf::Vector2f& outPos) const {
    for (int i = 0; i < supply.getChannelCount(); ++i) {
        if (supply.getChannelPin(i) == pin) {
            outPos = channelUI[static_cast<std::size_t>(i)].pinPos;
            return true;
        }
    }
    if (supply.getGndPin() == pin) {
        outPos = gndPinPos;
        return true;
    }
    return false;
}

// Renders the 4-channel Bench Power Supply panel: header, CH1-CH3 adjustable controls, Fixed 5V row,
// shared GND row, color-coded voltage readouts, and clickable terminal pins.
void PowerSupplyPanel::draw(sf::RenderWindow& window, const sf::Font& font,
                            const PowerSupply& supply, const Pin* selectedPin) const {
    drawBox(window, panelBounds, sf::Color(24, 28, 38), sf::Color(55, 62, 82), 1.5f);

    // Header
    sf::FloatRect header(panelBounds.position, {panelBounds.size.x, 32.0f});
    drawBox(window, header, sf::Color(32, 38, 52), sf::Color(55, 62, 82), 1.0f);
    drawCenteredText(window, font, "4-CH POWER SUPPLY", 12, sf::Color(235, 240, 250),
                     header.position.x + header.size.x * 0.5f,
                     header.position.y + header.size.y * 0.5f);

    auto drawTerminalPin = [&](sf::Vector2f pos, const Pin* pin, sf::Color fill) {
        if (pin == selectedPin) {
            sf::CircleShape ring(10.0f);
            ring.setOrigin({10.0f, 10.0f});
            ring.setPosition(pos);
            ring.setFillColor(sf::Color(255, 220, 70));
            window.draw(ring);
        }
        sf::CircleShape dot(6.5f);
        dot.setOrigin({6.5f, 6.5f});
        dot.setPosition(pos);
        dot.setFillColor(fill);
        dot.setOutlineThickness(1.8f);
        dot.setOutlineColor(sf::Color(245, 200, 80));
        window.draw(dot);
    };

    for (int i = 0; i < supply.getChannelCount(); ++i) {
        const PowerChannel& ch = supply.getChannel(i);
        const ChannelControlRects& ui = channelUI[static_cast<std::size_t>(i)];

        // Subtle row separator card
        sf::FloatRect rowCard({panelBounds.position.x + 22.0f, ui.pinPos.y - 20.0f},
                              {panelBounds.size.x - 30.0f, 44.0f});
        drawBox(window, rowCard, sf::Color(33, 38, 50), sf::Color(52, 58, 76), 1.0f);

        // Channel label
        drawLeftText(window, font, ch.name, 11,
                     ch.adjustable ? sf::Color(200, 215, 235) : sf::Color(250, 150, 150),
                     panelBounds.position.x + 28.0f, ui.pinPos.y);

        // Voltage display color (red if > 5.5V overvoltage!)
        float activeV = ch.enabled ? ch.voltage : 0.0f;
        sf::Color vColor = sf::Color(145, 155, 170);
        if (ch.enabled) {
            if (activeV > VoltageRules::SAFE_MAX)      vColor = sf::Color(255, 80, 80);
            else if (activeV >= VoltageRules::HIGH_MIN) vColor = sf::Color(85, 240, 125);
            else if (activeV > VoltageRules::LOW_MAX)   vColor = sf::Color(250, 195, 65);
        }

        if (ch.adjustable) {
            drawBox(window, ui.minusBtn, sf::Color(50, 56, 74), sf::Color(90, 98, 120), 1.0f);
            drawCenteredText(window, font, "-", 14, sf::Color::White,
                             ui.minusBtn.position.x + 12.0f, ui.minusBtn.position.y + 12.0f);

            drawCenteredText(window, font, formatVoltage(ch.voltage), 12, vColor,
                             (ui.minusBtn.position.x + ui.minusBtn.size.x + ui.plusBtn.position.x) * 0.5f,
                             ui.pinPos.y);

            drawBox(window, ui.plusBtn, sf::Color(50, 56, 74), sf::Color(90, 98, 120), 1.0f);
            drawCenteredText(window, font, "+", 14, sf::Color::White,
                             ui.plusBtn.position.x + 12.0f, ui.plusBtn.position.y + 12.0f);
        } else {
            drawCenteredText(window, font, "5.0V FIX", 12, vColor,
                             panelBounds.position.x + 128.0f, ui.pinPos.y);
        }

        // ON / OFF button
        sf::Color tFill = ch.enabled ? sf::Color(38, 130, 72) : sf::Color(130, 48, 48);
        drawBox(window, ui.toggleBtn, tFill, sf::Color(175, 185, 205), 1.0f);
        drawCenteredText(window, font, ch.enabled ? "ON" : "OFF", 11, sf::Color::White,
                         ui.toggleBtn.position.x + ui.toggleBtn.size.x * 0.5f,
                         ui.toggleBtn.position.y + ui.toggleBtn.size.y * 0.5f);

        // Output terminal pin on left edge facing the grid
        sf::Color pinFill = ch.enabled
            ? (activeV > VoltageRules::SAFE_MAX ? sf::Color(255, 70, 70) : sf::Color(235, 95, 75))
            : sf::Color(100, 65, 65);
        drawTerminalPin(ui.pinPos, supply.getChannelPin(i), pinFill);
    }

    // Shared GND terminal row
    sf::FloatRect gndCard({panelBounds.position.x + 22.0f, gndPinPos.y - 16.0f},
                          {panelBounds.size.x - 30.0f, 32.0f});
    drawBox(window, gndCard, sf::Color(30, 35, 48), sf::Color(60, 80, 120), 1.0f);
    drawLeftText(window, font, "GND (0V)  -  Common Ground", 11, sf::Color(150, 185, 240),
                 panelBounds.position.x + 32.0f, gndPinPos.y);
    drawTerminalPin(gndPinPos, supply.getGndPin(), sf::Color(80, 130, 215));
}
