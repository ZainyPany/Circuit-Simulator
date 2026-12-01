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

struct SimpleTab {
    FloatRect rect;
    string label;
};

int main() {
    ContextSettings settings;
    settings.antiAliasingLevel = 8;
    RenderWindow window(VideoMode({1180, 790}), "Hardware UI Showcase (Draft)",
                        Style::Default, State::Windowed, settings);
    window.setFramerateLimit(60);

    Font font;
    if (!font.openFromFile(FONT_PATH)) return 1;

    // Breadboard size selector tabs
    BreadboardSize activeSize = BreadboardSize::Double;
    SimpleTab sizeTabs[4] = {
        {FloatRect({20, 14}, {110, 28}), "Mini"},
        {FloatRect({138, 14}, {110, 28}), "Half"},
        {FloatRect({256, 14}, {110, 28}), "Full"},
        {FloatRect({374, 14}, {110, 28}), "Double"}
    };

    // Main double breadboard for full hardware UI showcase
    BreadboardView board({240, 56}, activeSize);
    PowerSupplyView supply(Vector2f(24, 56), font, true);
    KeypadView keypad(Vector2f(24, 330), font);

    // Interactive state for showcase components
    bool ledStates[5] = {true, true, false, true, false};
    int sevenSegDigit = 8;
    bool buzzerOn = false;
    bool slideOn = false;
    bool btn4Pressed = false;
    bool dip4States[4] = {true, false, true, false};
    bool dip8States[8] = {true, true, false, false, true, false, true, false};

    while (window.isOpen()) {
        // Build views for current breadboard size
        BreadboardView activeBoard({240, 56}, activeSize);

        // Top-half / primary board components (fit even on Full; Mini/Half show subset cleanly)
        vector<ICView> ics;
        ics.push_back(ICView(activeBoard, font, 0, ICModel::AND_7408, 0));
        if (activeBoard.getColumns() >= 30) {
            ics.push_back(ICView(activeBoard, font, 8,  ICModel::OR_7432, 0));
            ics.push_back(ICView(activeBoard, font, 16, ICModel::NOT_7404, 0));
            ics.push_back(ICView(activeBoard, font, 24, ICModel::NAND_7400, 0));
        }

        // Bottom-half board components (visible on Double breadboard, spaced with zero overlap)
        int auxBoard = (activeSize == BreadboardSize::Double) ? 1 : 0;
        if (activeSize == BreadboardSize::Double) {
            ics.push_back(ICView(activeBoard, font, 0, ICModel::XOR_7486, 1));
            ics.push_back(ICView(activeBoard, font, 8, ICModel::ADDER_7483, 1));
        }

        // Outputs: 5 LEDs (R, G, Y, B, W), 7-Seg, Buzzer
        LEDView leds[5] = {
            LEDView(activeBoard, 1,  ROW_J, LEDColor::Red,    ledStates[0], 0),
            LEDView(activeBoard, 4,  ROW_J, LEDColor::Green,  ledStates[1], 0),
            LEDView(activeBoard, 7,  ROW_J, LEDColor::Yellow, ledStates[2], 0),
            LEDView(activeBoard, 10, ROW_J, LEDColor::Blue,   ledStates[3], 0),
            LEDView(activeBoard, 13, ROW_J, LEDColor::White,  ledStates[4], 0)
        };
        SevenSegView sevenSeg(activeBoard, 17, Color(255, 65, 65), 0, auxBoard);
        sevenSeg.setDigit(sevenSegDigit);
        BuzzerView buzzer(activeBoard, font, 18, ROW_J, buzzerOn, 0);

        // Inputs: Slide, 4-pin Button, DIP-4, DIP-8
        SlideSwitchView  slideSw(activeBoard, font, 5,   ROW_B, "SW2", slideOn, 0);
        PushButtonView   btn4(activeBoard, font, 34,     ROW_E, "B4", btn4Pressed, true);

        DipSwitchView dip4(activeBoard, font, 23, 4, auxBoard);
        for (int i = 0; i < 4; i++) dip4.setBit(i, dip4States[i]);

        DipSwitchView dip8(activeBoard, font, 28, 8, auxBoard);
        for (int i = 0; i < 8; i++) dip8.setBit(i, dip8States[i]);

        // Basic 5 wire colors (RGB + Black + White) placed clear of switches and LEDs
        vector<WireView> wires;
        if (activeBoard.hasRails()) {
            wires.push_back(WireView(activeBoard.railPos(20, TOP_PLUS, 0),     activeBoard.holePos(20, ROW_A, 0), WireColor::Red));
            wires.push_back(WireView(activeBoard.railPos(22, TOP_MINUS, 0),    activeBoard.holePos(22, ROW_A, 0), WireColor::Black));
            wires.push_back(WireView(activeBoard.railPos(24, BOTTOM_PLUS, 0),  activeBoard.holePos(24, ROW_J, 0), WireColor::Green));
            wires.push_back(WireView(activeBoard.railPos(26, BOTTOM_MINUS, 0), activeBoard.holePos(26, ROW_J, 0), WireColor::Blue));
            wires.push_back(WireView(activeBoard.railPos(28, BOTTOM_PLUS, 0),  activeBoard.holePos(28, ROW_J, 0), WireColor::White));
        }

        while (auto event = window.pollEvent()) {
            if (event->is<Event::Closed>()) window.close();

            if (auto click = event->getIf<Event::MouseButtonPressed>()) {
                Vector2f p = window.mapPixelToCoords(click->position);

                // Size tabs
                for (int i = 0; i < 4; i++) {
                    if (sizeTabs[i].rect.contains(p)) {
                        activeSize = static_cast<BreadboardSize>(i);
                    }
                }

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

                int kr = -1, kc = -1;
                if (keypad.hitTest(p, &kr, &kc) != '\0') {
                    keypad.setPressedKey(kr, kc);
                }
            }
            if (event->is<Event::MouseButtonReleased>()) {
                keypad.clearPressedKey();
            }
        }

        window.clear(BACKGROUND);

        // Top bar tabs
        for (int i = 0; i < 4; i++) {
            bool selected = (static_cast<int>(activeSize) == i);
            drawRectOutline(window, sizeTabs[i].rect.position.x, sizeTabs[i].rect.position.y,
                            sizeTabs[i].rect.size.x, sizeTabs[i].rect.size.y,
                            selected ? Color(65, 115, 200) : Color(38, 42, 54),
                            Color(90, 96, 112), 1.0f);
            drawText(window, font, sizeTabs[i].label, 12, Color(240, 242, 248),
                     sizeTabs[i].rect.position.x + sizeTabs[i].rect.size.x * 0.5f,
                     sizeTabs[i].rect.position.y + sizeTabs[i].rect.size.y * 0.5f);
        }

        // Draw hardware components
        supply.draw(window);
        keypad.draw(window);
        activeBoard.draw(window);

        for (auto& w : wires) w.draw(window);
        for (auto& ic : ics) ic.draw(window);
        for (int i = 0; i < 5; i++) leds[i].draw(window);

        if (activeSize == BreadboardSize::Double) {
            dip4.draw(window);
            dip8.draw(window);
            sevenSeg.draw(window);
        }
        if (activeBoard.getColumns() >= 30) {
            slideSw.draw(window);
            buzzer.draw(window);
        }
        if (activeBoard.getColumns() >= 40) {
            btn4.draw(window);
        }

        // Footer legend for the remaining basic ICs (7447, 74138, 74148, 74151)
        drawText(window, font,
                 "Click any switch, button, LED, 7-seg, buzzer, or keypad key to test UI | "
                 "ICs: 7408, 7432, 7404, 7400, 7402, 7486, 74266, 7483, 7485, 7447, 74138, 74148, 74151",
                 11, Color(190, 195, 205), 590, 768);

        window.display();
    }

    return 0;
}
