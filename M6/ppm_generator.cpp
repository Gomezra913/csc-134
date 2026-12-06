#include <iostream>
#include <string>
#include <termios.h>
#include <unistd.h>

// Prototypes
void pixelColor(int x, int y, int moonX, int theme, int& r, int& g, int& b);
void previewInTerminal(int moonX, int theme);
void clearScreen();
int readMenuKey();

int main() {
    int moonX = 250;
    int theme = 2; // 1 = Classic Midnight, 2 = Cyberpunk Neon, 3 = Blood Moon
    int selected = 0;
    const int NUM_OPTIONS = 4;
    bool running = true;

    const std::string themeNames[4] = {
        "", "Classic Midnight", "Cyberpunk Neon", "Blood Moon"
    };

    while (running) {
        clearScreen();

        // 1. Live retro pixel-art banner
        previewInTerminal(moonX, theme);

        // 2. Interactive menu
        std::string options[NUM_OPTIONS] = {
            "Start Game",
            "Sky Theme: " + themeNames[theme],
            "Moon Position: " + std::to_string(moonX),
            "Quit"
        };

        std::cout << "========================================\n";
        std::cout << "          NIGHT CITY: MAIN MENU         \n";
        std::cout << "========================================\n";

        for (int i = 0; i < NUM_OPTIONS; ++i) {
            if (i == selected) {
                std::cout << "  \033[1;36m> " << options[i] << " <\033[0m\n";
            } else {
                std::cout << "    " << options[i] << "\n";
            }
        }

        std::cout << "----------------------------------------\n";
        std::cout << " [W/S or Arrows] Move   [Enter] Select\n";

        // 3. Read single keypress (no Enter needed to move)
        int key = readMenuKey();

        if (key == 1) { // Up
            selected = (selected - 1 + NUM_OPTIONS) % NUM_OPTIONS;
        } else if (key == 2) { // Down
            selected = (selected + 1) % NUM_OPTIONS;
        } else if (key == 3) { // Enter
            if (selected == 0) {
                clearScreen();
                std::cout << "=== STARTING GAME ===\n\n";
                std::cout << "(Drop your game loop function right here!)\n\n";
                std::cout << "Press Enter to return to the main menu...";
                std::cin.get();
            } else if (selected == 1) {
                theme = (theme % 3) + 1;
            } else if (selected == 2) {
                moonX += 50;
                if (moonX > 280) moonX = 40;
            } else if (selected == 3) {
                running = false;
            }
        }
    }

    clearScreen();
    std::cout << "Thanks for playing!\n";
    return 0;
}

// Definitions
void clearScreen() {
    std::cout << "\033[2J\033[H";
}

// Returns: 1 = Up, 2 = Down, 3 = Enter, 0 = Other
int readMenuKey() {
    termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    int result = 0;
    char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) == 1) {
        if (ch == 'w' || ch == 'W') {
            result = 1;
        } else if (ch == 's' || ch == 'S') {
            result = 2;
        } else if (ch == '\n' || ch == '\r') {
            result = 3;
        } else if (ch == '\033') {
            // Arrow key escape sequence: ESC [ A (up) or ESC [ B (down)
            char seq[2];
            if (read(STDIN_FILENO, &seq[0], 1) == 1 &&
                read(STDIN_FILENO, &seq[1], 1) == 1 &&
                seq[0] == '[') {
                if (seq[1] == 'A') result = 1;
                else if (seq[1] == 'B') result = 2;
            }
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return result;
}

void pixelColor(int x, int y, int moonX, int theme, int& r, int& g, int& b) {
    // 1. Ground / street (y = 290..319) with dashed center line
    if (y >= 290) {
        if (y >= 303 && y <= 306 && (x % 24 < 12)) {
            if (theme == 2) {
                r = 0; g = 230; b = 255;
            } else {
                r = 220; g = 180; b = 50;
            }
        } else {
            r = 12; g = 12; b = 18;
        }
        return;
    }

    // 2. Five skyscrapers
    bool b1 = (x >= 15 && x <= 75 && y >= 140);
    bool b2 = (x >= 70 && x <= 135 && y >= 95);
    bool b3 = (x >= 130 && x <= 195 && y >= 160);
    bool b4 = (x >= 190 && x <= 260 && y >= 110);
    bool b5 = (x >= 255 && x <= 310 && y >= 150);

    if (b1 || b2 || b3 || b4 || b5) {
        bool isWindow = (x % 12 >= 3 && x % 12 <= 8) && (y % 16 >= 4 && y % 16 <= 11);
        if (isWindow) {
            int wx = x / 12;
            int wy = y / 16;
            int state = (wx * 37 + wy * 17) % 5;

            if (theme == 2) {
                if (state == 0 || state == 1) {
                    r = 0; g = 240; b = 255;
                } else if (state == 2) {
                    r = 255; g = 60; b = 190;
                } else {
                    r = 25; g = 20; b = 45;
                }
            } else {
                if (state == 0 || state == 1) {
                    r = 255; g = 215; b = 80;
                } else if (state == 2) {
                    r = 200; g = 220; b = 255;
                } else {
                    r = 28; g = 32; b = 44;
                }
            }
        } else {
            r = 20; g = 22; b = 30;
        }
        return;
    }

    // 3. Rooftop antennas on Buildings 2 and 4 with tip lights
    bool ant1 = (x >= 102 && x <= 103 && y >= 72 && y < 95);
    bool ant2 = (x >= 224 && x <= 225 && y >= 88 && y < 110);
    if (ant1 || ant2) {
        if ((ant1 && y <= 75) || (ant2 && y <= 91)) {
            r = 255; g = 50; b = 50;
        } else {
            r = 45; g = 48; b = 60;
        }
        return;
    }

    // 4. Full moon at (moonX, 70), radius 32
    int dx = x - moonX;
    int dy = y - 70;
    int distSq = dx * dx + dy * dy;
    if (distSq <= 32 * 32) {
        if (theme == 3) {
            r = 230; g = 55; b = 45;
        } else if (theme == 2) {
            r = 240; g = 220; b = 255;
        } else {
            r = 245; g = 240; b = 200;
        }
        return;
    }

    // 5. Night sky vertical gradient
    if (theme == 2) {
        r = 18 + (y * 35) / 290;
        g = 10 + (y * 15) / 290;
        b = 45 + (y * 65) / 290;
    } else if (theme == 3) {
        r = 25 + (y * 45) / 290;
        g = 10 + (y * 12) / 290;
        b = 20 + (y * 20) / 290;
    } else {
        r = 10 + (y * 20) / 290;
        g = 15 + (y * 20) / 290;
        b = 40 + (y * 40) / 290;
    }

    // 6. Soft moon glow (radius 32..58)
    if (distSq <= 58 * 58) {
        int glow = (58 * 58 - distSq) * 55 / (58 * 58 - 32 * 32);
        if (theme == 3) {
            r += glow + 20;
            g += glow / 4;
            b += glow / 4;
        } else {
            r += glow;
            g += glow;
            b += glow;
        }
        if (r > 255) r = 255;
        if (g > 255) g = 255;
        if (b > 255) b = 255;
        return;
    }

    // 7. Scattered stars in the upper sky
    if (y < 165) {
        unsigned int hash = (static_cast<unsigned int>(x) * 73856093u) ^
                            (static_cast<unsigned int>(y) * 19349663u);
        if (hash % 260 == 0) {
            r = 235;
            g = 240;
            b = 255;
        }
    }
}

void previewInTerminal(int moonX, int theme) {
    const int WIDTH = 320;
    const int HEIGHT = 320;
    const int STEP = 8; // 40px wide, 20 terminal rows tall

    for (int y = 0; y < HEIGHT; y += STEP * 2) {
        for (int x = 0; x < WIDTH; x += STEP) {
            int r1 = 0, g1 = 0, b1 = 0;
            int r2 = 0, g2 = 0, b2 = 0;

            pixelColor(x, y, moonX, theme, r1, g1, b1);
            pixelColor(x, y + STEP, moonX, theme, r2, g2, b2);

            std::cout << "\033[38;2;" << r1 << ";" << g1 << ";" << b1 << "m"
                      << "\033[48;2;" << r2 << ";" << g2 << ";" << b2 << "m"
                      << "\u2580";
        }
        std::cout << "\033[0m\n";
    }
    std::cout << "\033[0m\n";
}