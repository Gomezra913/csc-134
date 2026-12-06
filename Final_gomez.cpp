/*
final
csc 134
12/6/2026
Gomez.R
*/
#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cctype>
using namespace std;

const int W = 21, H = 8;

struct Player { int x = 10, y = 4, sight = 4; bool hasLight = false, hasKey = false; };
struct Item   { int x, y; char glyph; string name, alias, room; bool taken; };

string g_map[H] = {
    "==========.==========",
    "##########G##########",
    "#########...#########",
    "#.O.#####...####....#",
    "#.*.............k...#",
    "#...#####...####....#",
    "#########...#########",
    "#####################"
};
bool g_vis[H][W] = {}, g_exp[H][W] = {};
Player g_p;
vector<Item> g_items = {
    {2, 4, '*', "flashlight", "light", "Stone Well", false},
    {16, 4, 'k', "key", "keys", "Rotting Cabin", false}
};
vector<string> g_log = {"> Your pocket radio hisses in the fog..."};

void addLog(const string& s) {
    g_log.push_back("> " + s);
    if (g_log.size() > 4) g_log.erase(g_log.begin());
}

string areaName(int x, int y) {
    if (y == 0) return "Empty Road";
    if (y <= 2) return "Rusted Gate";
    if (x <= 4) return "Stone Well";
    if (x >= 15) return "Rotting Cabin";
    return "Foggy Trail";
}

string areaDesc(const string& a) {
    if (a == "Empty Road")    return "Moonlight hits the empty road. You escaped!";
    if (a == "Rusted Gate")   return "A padlocked iron gate blocks the northern road.";
    if (a == "Stone Well")    return "A mossy stone well sits in a cold clearing.";
    if (a == "Rotting Cabin") return "Damp, collapsing timbers surround you.";
    return "Thick fog swallows the forest trail.";
}

void computeFOV() {
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) g_vis[y][x] = false;
    g_vis[g_p.y][g_p.x] = g_exp[g_p.y][g_p.x] = true;
    for (int i = 0; i < 120; i++) {
        double a = i * 6.2831853 / 120.0, rx = g_p.x + 0.5, ry = g_p.y + 0.5;
        for (double d = 0; d <= g_p.sight; d += 0.45) {
            int tx = static_cast<int>(floor(rx)), ty = static_cast<int>(floor(ry));
            if (tx < 0 || ty < 0 || tx >= W || ty >= H) break;
            g_vis[ty][tx] = g_exp[ty][tx] = true;
            if (g_map[ty][tx] == '#' || g_map[ty][tx] == 'G') break;
            rx += cos(a) * 0.45; ry += sin(a) * 0.45;
        }
    }
}

void takeItem(Item& it) {
    it.taken = true;
    g_map[it.y][it.x] = '.';
    if (it.name == "flashlight") { g_p.hasLight = true; g_p.sight = 8; }
    if (it.name == "key") g_p.hasKey = true;
    addLog("Picked up the " + it.name + ".");
}

void render() {
    string area = areaName(g_p.x, g_p.y);
    cout << "\033[2J\033[H====================================================\n"
         << " THROUGH THE FOG | " << area << " | Sight: " << g_p.sight << "\n"
         << " " << areaDesc(area) << "\n"
         << "====================================================\n";
    vector<string> leg = {" LEGEND:", "  @ You", "  * Flashlight", "  k Key", "  G Rusted Gate", "  # Trees/Wall", "  O Stone Well"};
    for (int y = 0; y < H; y++) {
        cout << " ";
        for (int x = 0; x < W; x++) {
            if (x == g_p.x && y == g_p.y) cout << '@';
            else if (!g_vis[y][x] && !g_exp[y][x]) cout << ' ';
            else {
                char ch = g_map[y][x];
                cout << (ch == '.' ? (g_vis[y][x] ? '.' : ',') : ch);
            }
        }
        if (y < static_cast<int>(leg.size())) cout << "  " << leg[y];
        cout << "\n";
    }
    cout << "----------------------------------------------------\n"
         << " [W/A/S/D] Move | [take <item>] | [I] Inv | [R] Radio | [Q] Quit\n"
         << "----------------------------------------------------\n";
    for (const string& s : g_log) cout << " " << s << "\n";
}

string clean(string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return (a == string::npos) ? "" : s.substr(a, b - a + 1);
}

int main() {
    computeFOV();
    bool won = false;
    string line;

    while (!won) {
        render();
        cout << "\n Command > ";
        if (!getline(cin, line)) break;
        string cmd = clean(line);

        if (cmd == "q" || cmd == "quit") { cout << "\nYou fade into the fog.\n"; return 0; }
        if (cmd == "i" || cmd == "inv" || cmd == "inventory") {
            string inv = "Inventory: ";
            if (g_p.hasLight) inv += "[Flashlight] ";
            if (g_p.hasKey)   inv += "[Key] ";
            if (!g_p.hasLight && !g_p.hasKey) inv += "(empty)";
            addLog(inv); continue;
        }
        if (cmd == "r" || cmd == "radio") {
            if (!g_p.hasLight) addLog("*static* ...check the Stone Well to the west...");
            else if (!g_p.hasKey) addLog("*static* ...check the Rotting Cabin to the east...");
            else addLog("*static* ...head north to the Rusted Gate!");
            continue;
        }

        string target;
        for (const string& pre : {"pick up ", "take ", "grab ", "get "})
            if (cmd.rfind(pre, 0) == 0) target = clean(cmd.substr(pre.size()));
        if (!target.empty()) {
            bool found = false;
            for (Item& it : g_items) {
                if (!it.taken && it.room == areaName(g_p.x, g_p.y) &&
                    (target == it.name || target == it.alias)) {
                    takeItem(it); computeFOV(); found = true; break;
                }
            }
            if (!found) addLog("Nothing like that here to take.");
            continue;
        }

        int dx = 0, dy = 0;
        if (cmd == "w" || cmd == "n" || cmd == "north")     dy = -1;
        else if (cmd == "s" || cmd == "south")              dy = 1;
        else if (cmd == "a" || cmd == "west")               dx = -1;
        else if (cmd == "d" || cmd == "e" || cmd == "east") dx = 1;
        else { addLog("Unknown command."); continue; }

        int nx = g_p.x + dx, ny = g_p.y + dy;
        if (nx < 0 || ny < 0 || nx >= W || ny >= H) { addLog("The fog is too thick to go that way."); continue; }

        char tile = g_map[ny][nx];
        if (tile == 'G') {
            if (g_p.hasKey && g_p.hasLight) { g_p.x = nx; g_p.y = ny - 1; won = true; computeFOV(); break; }
            if (!g_p.hasKey && !g_p.hasLight) addLog("Gate is padlocked and pitch black. Need key & flashlight.");
            else if (!g_p.hasKey) addLog("Too locked—you need a key for the padlock.");
            else addLog("Unlocked, but too dark past the trees without a flashlight.");
            continue;
        }
        if (tile == '#' || tile == 'O' || tile == '=') { addLog("The fog is too thick to go that way."); continue; }

        g_p.x = nx; g_p.y = ny;
        for (Item& it : g_items) if (!it.taken && it.x == g_p.x && it.y == g_p.y) takeItem(it);
        computeFOV();
    }

    if (won) { render(); cout << "\n=== YOU ESCAPED TO THE EMPTY ROAD! ===\n"; }
    return 0;
}