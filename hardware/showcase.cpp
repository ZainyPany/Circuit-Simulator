#include <vector>
#include <string>
#include "hardware/BreadboardView.hpp"
#include "hardware/ICView.hpp"
#include "hardware/LEDView.hpp"
#include "hardware/WireView.hpp"
#include "hardware/PushButtonView.hpp"
#include "hardware/PowerSupplyView.hpp"
#include "hardware/InputViews.hpp"
#include "hardware/OutputViews.hpp"
#include "hardware/Draw.hpp"
#include "hardware/Theme.hpp"

int main() {
    ContextSettings settings;
    settings.antiAliasingLevel = 8;
    RenderWindow window(VideoMode({960, 430}), "Hardware UI Showcase (Half Breadboard)",
                        Style::Default, State::Windowed, settings);
    window.setFramerateLimit(60);

    Font font;
    if (!font.openFromFile(FONT_PATH)) return 1;

    BreadboardView board({240, 46}, BreadboardSize::Half);
    PowerSupplyView supply(Vector2f(24, 46), font, true);

    // Interactive state for showcase components
    bool ledStates[5] = {true, true, false, true, false};
    int sevenSegDigit = 8;
    bool buzzerOn = false;
    bool slideOn = false;
    bool btn4Pressed = false;
    bool dip4States[4] = {true, false, true, false};
    bool dip8States[8] = {true, true, false, false, true, false, true, false};

    while (window.isOpen()) {
        // Center groove components (cols 0..29, spaced with zero overlap)
        ICView           icAnd(board, font, 0, ICModel::AND_7408);
        SevenSegView     sevenSeg(board, 7, Color(255, 65, 65), 0);
        sevenSeg.setDigit(sevenSegDigit);

        DipSwitchView    dip4(board, font, 13, 4);
        for (int i = 0; i < 4; i++) dip4.setBit(i, dip4States[i]);

        DipSwitchView    dip8(board, font, 18, 8);
        for (int i = 0; i < 8; i++) dip8.setBit(i, dip8States[i]);

        PushButtonView   btn4(board, font, 27, ROW_E, "B4", btn4Pressed, true);

        // Top row input & bottom row outputs
        SlideSwitchView  slideSw(board, font, 2, ROW_B, "SW2", slideOn);
        LEDView leds[5] = {
            LEDView(board, 1,  ROW_J, LEDColor::Red,    ledStates[0]),
            LEDView(board, 4,  ROW_J, LEDColor::Green,  ledStates[1]),
            LEDView(board, 7,  ROW_J, LEDColor::Yellow, ledStates[2]),
            LEDView(board, 10, ROW_J, LEDColor::Blue,   ledStates[3]),
            LEDView(board, 13, ROW_J, LEDColor::White,  ledStates[4])
        };
        BuzzerView buzzer(board, font, 18, ROW_J, buzzerOn);

        // Basic 5 wire colors (RGB + Black + White), avoiding rail gap cols (5, 11, 17, 23, 29)
        vector<WireView> wires = {
            WireView(board.railPos(10, TOP_PLUS),  board.holePos(10, ROW_A), WireColor::Red),
            WireView(board.railPos(12, TOP_MINUS), board.holePos(12, ROW_A), WireColor::Black),
            WireView(board.railPos(14, TOP_PLUS),  board.holePos(14, ROW_A), WireColor::Green),
            WireView(board.railPos(16, TOP_MINUS), board.holePos(16, ROW_A), WireColor::Blue),
            WireView(board.railPos(18, TOP_PLUS),  board.holePos(18, ROW_A), WireColor::White)
        };

        while (auto event = window.pollEvent()) {
            if (event->is<Event::Closed>()) window.close();

            if (auto click = event->getIf<Event::MouseButtonPressed>()) {
                Vector2f p = window.mapPixelToCoords(click->position);

                if (supply.containsSwitch(p)) supply.setEnabled(!supply.isEnabled());
                if (slideSw.contains(p)) slideOn = !slideOn;
                if (btn4.contains(p)) btn4Pressed = !btn4Pressed;
                if (buzzer.contains(p)) buzzerOn = !buzzerOn;
                if (sevenSeg.contains(p)) sevenSegDigit = (sevenSegDigit + 1) % 16;

                for (int i = 0; i < 5; i++) {
                    if (leds[i].contains(p)) ledStates[i] = !ledStates[i];
                }

                int dipIdx = -1;
                if (dip4.containsBit(p, dipIdx)) dip4States[dipIdx] = !dip4States[dipIdx];
                if (dip8.containsBit(p, dipIdx)) dip8States[dipIdx] = !dip8States[dipIdx];
            }
        }

        window.clear(BACKGROUND);

        supply.draw(window);
        board.draw(window);

        for (auto& w : wires) w.draw(window);
        icAnd.draw(window);
        sevenSeg.draw(window);
        dip4.draw(window);
        dip8.draw(window);
        btn4.draw(window);
        slideSw.draw(window);
        for (int i = 0; i < 5; i++) leds[i].draw(window);
        buzzer.draw(window);

        drawText(window, font,
                 "Half Breadboard Hardware Showcase | Click any switch, button, LED, 7-seg, or buzzer to test UI",
                 11, Color(190, 195, 205), 480, 405);

        window.display();
    }

    return 0;
}
