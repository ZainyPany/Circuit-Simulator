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
    RenderWindow window(VideoMode({1180, 760}), "Hardware UI Showcase (Draft)",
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
    bool toggleOn = true;
    bool slideOn = false;
    bool clkHigh = true;
    bool btn2Pressed = false;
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
            ics.push_back(ICView(activeBoard, font, 23, ICModel::NAND_7400, 0));
        }
        if (activeBoard.getColumns() >= 40) {
            ics.push_back(ICView(activeBoard, font, 31, ICModel::NOR_7402, 0));
        }

        // Bottom-half board components (visible on Double breadboard)
        if (activeSize == BreadboardSize::Double) {
            ics.push_back(ICView(activeBoard, font, 0,  ICModel::XOR_7486, 1));
            ics.push_back(ICView(activeBoard, font, 8,  ICModel::XNOR_74266, 1));
            ics.push_back(ICView(activeBoard, font, 16, ICModel::ADDER_7483, 1));
            ics.push_back(ICView(activeBoard, font, 25, ICModel::COMPARATOR_7485, 1));
        }

        // Outputs: 5 LEDs (R, G, Y, B, W), 7-Seg, Buzzer
        LEDView leds[5] = {
            LEDView(activeBoard, 1,  ROW_J, LEDColor::Red,    ledStates[0], 0),
            LEDView(activeBoard, 3,  ROW_J, LEDColor::Green,  ledStates[1], 0),
            LEDView(activeBoard, 5,  ROW_J, LEDColor::Yellow, ledStates[2], 0),
            LEDView(activeBoard, 7,  ROW_J, LEDColor::Blue,   ledStates[3], 0),
            LEDView(activeBoard, 9,  ROW_J, LEDColor::White,  ledStates[4], 0)
        };
        SevenSegView sevenSeg(activeBoard, 12, Color(255, 65, 65), 0, 0);
        sevenSeg.setDigit(sevenSegDigit);
        BuzzerView buzzer(activeBoard, font, 12, ROW_J, buzzerOn, 0);

        // Inputs: Toggle, Slide, Clock, 2-pin Button, 4-pin Button, DIP-4, DIP-8
        ToggleSwitchView toggleSw(activeBoard, font, 0, ROW_B, "TOG", toggleOn, 0);
        SlideSwitchView  slideSw(activeBoard, font, 4, ROW_B, "SW2", slideOn, 0);
        ClockView        clk(activeBoard, font, 7, ROW_B, "CLK", clkHigh, 0);
        PushButtonView   btn2(activeBoard, font, 10, ROW_B, "B2", btn2Pressed, false);
        PushButtonView   btn4(activeBoard, font, 34, ROW_E, "B4", btn4Pressed, true);

        DipSwitchView dip4(activeBoard, font, 18, 4, 0);
        for (int i = 0; i < 4; i++) dip4.setBit(i, dip4States[i]);

        DipSwitchView dip8(activeBoard, font, 24, 8, 0);
        for (int i = 0; i < 8; i++) dip8.setBit(i, dip8States[i]);

        // Basic 5 wire colors (RGB + Black + White)
        vector<WireView> wires;
        if (activeBoard.hasRails()) {
            wires.push_back(WireView(activeBoard.railPos(0, TOP_PLUS, 0),    activeBoard.holePos(0, ROW_A, 0), WireColor::Red));
            wires.push_back(WireView(activeBoard.railPos(2, TOP_MINUS, 0),   activeBoard.holePos(2, ROW_A, 0), WireColor::Black));
            wires.push_back(WireView(activeBoard.railPos(4, BOTTOM_PLUS, 0), activeBoard.holePos(4, ROW_J, 0), WireColor::Green));
            wires.push_back(WireView(activeBoard.railPos(6, BOTTOM_MINUS, 0),activeBoard.holePos(6, ROW_J, 0), WireColor::Blue));
            wires.push_back(WireView(activeBoard.railPos(8, BOTTOM_PLUS, 0), activeBoard.holePos(8, ROW_J, 0), WireColor::White));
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
                if (toggleSw.contains(p)) toggleOn = !toggleOn;
                if (slideSw.contains(p)) slideOn = !slideOn;
                if (clk.contains(p)) clkHigh = !clkHigh;
                if (btn2.contains(p)) btn2Pressed = !btn2Pressed;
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

        if (activeBoard.getColumns() >= 30) {
            toggleSw.draw(window);
            slideSw.draw(window);
            clk.draw(window);
            btn2.draw(window);
            dip4.draw(window);
            dip8.draw(window);
            sevenSeg.draw(window);
            buzzer.draw(window);
        }
        if (activeBoard.getColumns() >= 40) {
            btn4.draw(window);
        }

        // Footer legend for the remaining basic ICs (7447, 74138, 74148, 74151)
        drawText(window, font,
                 "Click any switch, button, LED, 7-seg, buzzer, or keypad key to test UI | "
                 "ICs: 7408, 7432, 7404, 7400, 7402, 7486, 74266, 7483, 7485, 7447, 74138, 74148, 74151",
                 11, Color(190, 195, 205), 590, 738);

        window.display();
    }

    return 0;
}
