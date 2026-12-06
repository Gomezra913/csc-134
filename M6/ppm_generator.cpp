#include <fstream>
#include <iostream>

// Prototypes
void pixelColor(int x, int y, int moonX, int theme, int& r, int& g, int& b);

int main() {
    const int WIDTH = 320;
    const int HEIGHT = 320;

    int moonX = 250;
    int theme = 1;

    std::cout << "=== Night City Skyline Generator ===\n";
    std::cout << "Enter moon X position (40 to 280, default 250): ";
    if (!(std::cin >> moonX)) {
        moonX = 250;
    }
    if (moonX < 40) moonX = 40;
    if (moonX > 280) moonX = 280;

    std::cout << "Choose a theme:\n";
    std::cout << "  1 = Classic Midnight\n";
    std::cout << "  2 = Cyberpunk Neon\n";
    std::cout << "  3 = Blood Moon\n";
    std::cout << "Selection (1-3): ";
    if (!(std::cin >> theme) || theme < 1 || theme > 3) {
        theme = 1;
    }

    std::ofstream out("output.ppm");
    if (!out) {
        std::cerr << "Error: Could not open output.ppm for writing.\n";
        return 1;
    }

    // PPM P3 header
    out << "P3\n";
    out << WIDTH << " " << HEIGHT << "\n";
    out << "255\n";

    // Generate each pixel row by row
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            int r = 0, g = 0, b = 0;
            pixelColor(x, y, moonX, theme, r, g, b);
            out << r << " " << g << " " << b << "\n";
        }
    }

    out.close();
    std::cout << "Generated output.ppm successfully.\n";
    return 0;
}

// Definitions
void pixelColor(int x, int y, int moonX, int theme, int& r, int& g, int& b) {
    // 1. Ground / street (y = 290..319) with dashed center line
    if (y >= 290) {
        if (y >= 303 && y <= 306 && (x % 24 < 12)) {
            if (theme == 2) {
                r = 0; g = 230; b = 255;   // Neon cyan stripe
            } else {
                r = 220; g = 180; b = 50;  // Classic yellow stripe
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
                // Cyberpunk Neon windows
                if (state == 0 || state == 1) {
                    r = 0; g = 240; b = 255;     // Cyan
                } else if (state == 2) {
                    r = 255; g = 60; b = 190;    // Magenta
                } else {
                    r = 25; g = 20; b = 45;      // Off
                }
            } else {
                // Classic / Blood Moon windows
                if (state == 0 || state == 1) {
                    r = 255; g = 215; b = 80;    // Warm yellow
                } else if (state == 2) {
                    r = 200; g = 220; b = 255;   // Cool white
                } else {
                    r = 28; g = 32; b = 44;      // Off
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
            r = 230; g = 55; b = 45;   // Blood moon
        } else if (theme == 2) {
            r = 240; g = 220; b = 255; // Pale lilac moon
        } else {
            r = 245; g = 240; b = 200; // Classic cream moon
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