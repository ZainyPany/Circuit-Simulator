#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include "grid_sim/model/PowerSupply.hpp"

struct ChannelControlRects {
    sf::FloatRect minusBtn;
    sf::FloatRect plusBtn;
    sf::FloatRect toggleBtn;
    sf::Vector2f pinPos;
};

// Top-Right Bench Power Supply UI:
//   - 3 Adjustable channels (CH1, CH2, CH3) with [-], [+], ON/OFF, and output pin
//   - 1 Fixed 5V channel with ON/OFF and output pin
//   - Shared GND (0V) output pin
class PowerSupplyPanel {
private:
    sf::FloatRect panelBounds;
    std::vector<ChannelControlRects> channelUI;
    sf::Vector2f gndPinPos;

    void buildLayout();

public:
    PowerSupplyPanel(float x, float y, float width, float height);

    // Returns true if user clicked a channel toggle or +/- voltage button
    bool handleClick(sf::Vector2f mousePos, PowerSupply& supply);

    // Returns clicked power/GND pin (or nullptr)
    Pin* findPinAt(sf::Vector2f mousePos, const PowerSupply& supply) const;

    // Looks up screen position if `pin` belongs to PowerSupply
    bool getPinPosition(const Pin* pin, const PowerSupply& supply, sf::Vector2f& outPos) const;

    void draw(sf::RenderWindow& window, const sf::Font& font,
              const PowerSupply& supply, const Pin* selectedPin) const;
};
