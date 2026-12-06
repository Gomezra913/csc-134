/**
 * CRYPT OF THE ROT - First-Year Procedural C++ Edition
 * 
 * A turn-based ASCII roguelike featuring:
 * - Procedural dungeon room generation with pillars and rubble
 * - Raycasted Fog of War (Unseen void, explored memory, active line of sight)
 * - Melee and ranged weapons, health/sight pickups, and trapdoor progression
 * - Multiple zombie archetypes with distinct movement and attack behaviors
 * 
 * Compilation: g++ -std=c++17 -O2 crypt_of_the_rot.cpp -o crypt
 * Note: Uses standard console I/O (black & white ASCII) with a clean render()
 * function that can later be adapted to ncurses/PDCurses.
 */

#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <algorithm>
#include <cctype>

using namespace std;

// --- MAP & TILE CONSTANTS ---
const int MAP_WIDTH = 44;
const int MAP_HEIGHT = 22;

const int TILE_FLOOR  = 0;
const int TILE_WALL   = 1;
const int TILE_PILLAR = 2;
const int TILE_RUBBLE = 3;
const int TILE_STAIRS = 4;

// --- SIMPLE DATA STRUCTURES (POD Structs) ---
struct Weapon {
    string name;
    char glyph;
    bool isRanged;
    int dmg;
    int range;
    bool cleave;
    bool knockback;
    string desc;
};

struct Player {
    int x;
    int y;
    int hp;
    int maxHp;
    int sight;
    Weapon weapon;
};

struct Zombie {
    int id;
    int x;
    int y;
    string type;   // "shambler", "runner", "spitter", "brute"
    string name;
    char glyph;
    int hp;
    int maxHp;
    int dmg;
    double speed;  // 1.0 = normal, 2.0 = fast, 0.5 = slow
    int range;
    int cooldown;
    bool alerted;
};

struct Item {
    int x;
    int y;
    string kind;   // "weapon", "heart", "lantern"
    char glyph;
    string name;
    Weapon weaponData;
};

// --- GLOBAL GAME STATE (Procedural Style) ---
int g_floor = 1;
int g_turn = 0;
int g_kills = 0;
bool g_isGameOver = false;
bool g_aimingMode = false;
int g_nextZombieId = 1;

int g_map[MAP_HEIGHT][MAP_WIDTH];
bool g_visible[MAP_HEIGHT][MAP_WIDTH];
bool g_explored[MAP_HEIGHT][MAP_WIDTH];

Player g_player;
vector<Zombie> g_zombies;
vector<Item> g_items;
vector<string> g_messageLog;

// Weapon catalog
const vector<Weapon> WEAPON_CATALOG = {
    {"Rusty Shiv",      't', false, 1, 1, false, false, "Short, jagged blade."},
    {"Butcher Cleaver", '/', false, 2, 1, true,  false, "Hits adjacent enemies too!"},
    {"Iron Mace",       'P', false, 2, 1, false, true,  "Knocks zombies back 1 tile."},
    {"Bone Katana",     'X', false, 3, 1, false, false, "Razor-sharp cursed blade."},
    {"Hand Crossbow",   ')', true,  2, 6, false, false, "Fires bolts up to 6 tiles."},
    {"Sawed-Off",       '=', true,  4, 3, false, false, "Devastating 3-tile blast."}
};

// --- HELPER FUNCTIONS ---

// Adds a line to the scrolling chronicle log (keeps last 5 messages)
void addLog(const string& msg) {
    g_messageLog.push_back("> " + msg);
    if (g_messageLog.size() > 5) {
        g_messageLog.erase(g_messageLog.begin());
    }
}

// Euclidean distance between two grid coordinates
double getDistance(int x1, int y1, int x2, int y2) {
    double dx = static_cast<double>(x2 - x1);
    double dy = static_cast<double>(y2 - y1);
    return sqrt(dx * dx + dy * dy);
}

// Random integer in inclusive range [minVal, maxVal]
int randRange(int minVal, int maxVal) {
    return minVal + (rand() % (maxVal - minVal + 1));
}

// Checks if a tile can be walked onto by the player or a zombie
bool isTileWalkable(int x, int y) {
    if (x < 0 || y < 0 || x >= MAP_WIDTH || y >= MAP_HEIGHT) return false;
    int tile = g_map[y][x];
    if (tile == TILE_WALL || tile == TILE_PILLAR || tile == TILE_RUBBLE) return false;
    if (x == g_player.x && y == g_player.y) return false;

    for (size_t i = 0; i < g_zombies.size(); i++) {
        if (g_zombies[i].x == x && g_zombies[i].y == y) return false;
    }
    return true;
}

// Bresenham line-of-sight check (used by Spitters)
bool hasLineOfSight(int x0, int y0, int x1, int y1) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;

    int cx = x0;
    int cy = y0;

    while (cx != x1 || cy != y1) {
        if ((cx != x0 || cy != y0) &&
            (g_map[cy][cx] == TILE_WALL || g_map[cy][cx] == TILE_PILLAR)) {
            return false;
        }
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; cx += sx; }
        if (e2 < dx)  { err += dx; cy += sy; }
    }
    return true;
}

// Finds a random floor tile away from entities and optionally away from player
void findEmptyTile(int minX, int minY, int maxX, int maxY, int minPlayerDist, int& outX, int& outY) {
    for (int attempts = 0; attempts < 300; attempts++) {
        int x = randRange(minX, maxX);
        int y = randRange(minY, maxY);

        if (g_map[y][x] != TILE_FLOOR) continue;
        if (x == g_player.x && y == g_player.y) continue;
        if (minPlayerDist > 0 && getDistance(x, y, g_player.x, g_player.y) < minPlayerDist) continue;

        bool occupied = false;
        for (size_t i = 0; i < g_zombies.size(); i++) {
            if (g_zombies[i].x == x && g_zombies[i].y == y) occupied = true;
        }
        for (size_t i = 0; i < g_items.size(); i++) {
            if (g_items[i].x == x && g_items[i].y == y) occupied = true;
        }
        if (occupied) continue;

        outX = x;
        outY = y;
        return;
    }
    outX = minX + 1;
    outY = minY + 1;
}

// --- FOG OF WAR: RAYCAST SHADOWCASTING ---
void computeFOV() {
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            g_visible[y][x] = false;
        }
    }

    int radius = g_player.sight;
    int px = g_player.x;
    int py = g_player.y;

    g_visible[py][px] = true;
    g_explored[py][px] = true;

    const int steps = 180;
    const double PI = 3.14159265358979323846;

    for (int i = 0; i < steps; i++) {
        double angle = (static_cast<double>(i) / steps) * PI * 2.0;
        double dx = cos(angle) * 0.45;
        double dy = sin(angle) * 0.45;

        double rx = px + 0.5;
        double ry = py + 0.5;
        double distanceTraveled = 0.0;

        while (distanceTraveled <= radius) {
            int tx = static_cast<int>(floor(rx));
            int ty = static_cast<int>(floor(ry));

            if (tx < 0 || ty < 0 || tx >= MAP_WIDTH || ty >= MAP_HEIGHT) break;

            g_visible[ty][tx] = true;
            g_explored[ty][tx] = true;

            // Walls and Pillars block sight beyond them
            if (g_map[ty][tx] == TILE_WALL || g_map[ty][tx] == TILE_PILLAR) {
                break;
            }

            rx += dx;
            ry += dy;
            distanceTraveled += 0.45;
        }
    }
}

// --- DUNGEON GENERATION ---
void generateFloor() {
    // Clear grids and entity lists
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            g_map[y][x] = TILE_FLOOR;
            g_visible[y][x] = false;
            g_explored[y][x] = false;
        }
    }
    g_zombies.clear();
    g_items.clear();

    // 1. Outer Walls
    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            if (x == 0 || y == 0 || x == MAP_WIDTH - 1 || y == MAP_HEIGHT - 1) {
                g_map[y][x] = TILE_WALL;
            }
        }
    }

    // 2. Random scattered pillars & interior crypt obstacles
    for (int i = 0; i < 16; i++) {
        int wx = randRange(2, MAP_WIDTH - 3);
        int wy = randRange(2, MAP_HEIGHT - 3);
        if (randRange(1, 100) <= 35) {
            g_map[wy][wx] = TILE_PILLAR;
        }
    }

    int patternCount = randRange(10, 16);
    for (int i = 0; i < patternCount; i++) {
        int cx = randRange(4, MAP_WIDTH - 5);
        int cy = randRange(4, MAP_HEIGHT - 5);
        int shape = randRange(0, 2);

        if (shape == 0) {
            g_map[cy][cx] = TILE_PILLAR;
        } else if (shape == 1) {
            g_map[cy][cx] = TILE_PILLAR;
            g_map[cy][cx + 1] = TILE_PILLAR;
        } else {
            g_map[cy][cx] = TILE_RUBBLE;
        }
    }

    // 3. Place Player safely in upper-left quadrant
    findEmptyTile(3, 3, 10, 9, 0, g_player.x, g_player.y);

    // Clear 3x3 safe zone around player
    for (int dy = -1; dy <= 1; dy++) {
        for (int dx = -1; dx <= 1; dx++) {
            int nx = g_player.x + dx;
            int ny = g_player.y + dy;
            if (nx > 0 && ny > 0 && nx < MAP_WIDTH - 1 && ny < MAP_HEIGHT - 1) {
                g_map[ny][nx] = TILE_FLOOR;
            }
        }
    }

    // 4. Place Trapdoor (Stairs) far from player
    int sx, sy;
    findEmptyTile(MAP_WIDTH - 14, MAP_HEIGHT - 9, MAP_WIDTH - 3, MAP_HEIGHT - 3, 0, sx, sy);
    if (getDistance(g_player.x, g_player.y, sx, sy) < 12.0) {
        findEmptyTile(2, 2, MAP_WIDTH - 3, MAP_HEIGHT - 3, 14, sx, sy);
    }
    g_map[sy][sx] = TILE_STAIRS;

    // 5. Spawn Weapons (2 per floor)
    for (int i = 0; i < 2; i++) {
        int ix, iy;
        findEmptyTile(2, 2, MAP_WIDTH - 3, MAP_HEIGHT - 3, 4, ix, iy);
        int wIdx = randRange(1, static_cast<int>(WEAPON_CATALOG.size()) - 1);
        Weapon wpn = WEAPON_CATALOG[wIdx];

        Item it;
        it.x = ix;
        it.y = iy;
        it.kind = "weapon";
        it.glyph = wpn.glyph;
        it.name = wpn.name;
        it.weaponData = wpn;
        g_items.push_back(it);
    }

    // 6. Spawn Rotten Hearts (+2 HP)
    int heartCount = randRange(2, 3);
    for (int i = 0; i < heartCount; i++) {
        int hx, hy;
        findEmptyTile(2, 2, MAP_WIDTH - 3, MAP_HEIGHT - 3, 4, hx, hy);
        Item it;
        it.x = hx;
        it.y = hy;
        it.kind = "heart";
        it.glyph = '+';
        it.name = "Rotten Heart (+2 HP)";
        g_items.push_back(it);
    }

    // 7. Spawn Lantern Oil (+1 Sight)
    if (g_player.sight < 8) {
        int lx, ly;
        findEmptyTile(2, 2, MAP_WIDTH - 3, MAP_HEIGHT - 3, 5, lx, ly);
        Item it;
        it.x = lx;
        it.y = ly;
        it.kind = "lantern";
        it.glyph = '*';
        it.name = "Lantern Oil (+1 Sight)";
        g_items.push_back(it);
    }

    // 8. Spawn Zombies scaled by Floor
    int zombieCount = 7 + g_floor * 3;
    int bonusHp = (g_floor - 1) / 3;

    for (int i = 0; i < zombieCount; i++) {
        int zx, zy;
        findEmptyTile(2, 2, MAP_WIDTH - 3, MAP_HEIGHT - 3, 6, zx, zy);
        int roll = randRange(1, 100);

        Zombie z;
        z.id = g_nextZombieId++;
        z.x = zx;
        z.y = zy;
        z.cooldown = 0;
        z.alerted = false;

        if (g_floor >= 2 && roll > 78) {
            z.type = "brute";
            z.name = "Flesh Brute";
            z.glyph = 'Z';
            z.hp = 6 + bonusHp;
            z.dmg = 2;
            z.speed = 0.5;
            z.range = 1;
        } else if (g_floor >= 2 && roll > 58) {
            z.type = "spitter";
            z.name = "Bile Spitter";
            z.glyph = 'S';
            z.hp = 3 + bonusHp;
            z.dmg = 1;
            z.speed = 1.0;
            z.range = 5;
        } else if (roll > 42) {
            z.type = "runner";
            z.name = "Feral Runner";
            z.glyph = 'r';
            z.hp = 2 + bonusHp;
            z.dmg = 1;
            z.speed = 2.0;
            z.range = 1;
        } else {
            z.type = "shambler";
            z.name = "Rot Shambler";
            z.glyph = 'z';
            z.hp = 2 + bonusHp;
            z.dmg = 1;
            z.speed = 1.0;
            z.range = 1;
        }
        z.maxHp = z.hp;
        g_zombies.push_back(z);
    }

    computeFOV();
}

// --- COMBAT & ITEM INTERACTIONS ---

void damageZombie(int zombieId, int amount, const string& verb) {
    for (size_t i = 0; i < g_zombies.size(); i++) {
        if (g_zombies[i].id == zombieId) {
            g_zombies[i].hp -= amount;
            g_zombies[i].alerted = true;

            if (g_zombies[i].hp <= 0) {
                addLog(verb + " for " + to_string(amount) + " DMG -- destroyed!");
                g_zombies.erase(g_zombies.begin() + i);
                g_kills++;
            } else {
                addLog(verb + " for " + to_string(amount) + " DMG (" +
                       to_string(g_zombies[i].hp) + "/" + to_string(g_zombies[i].maxHp) + " HP).");
            }
            return;
        }
    }
}

void meleeAttack(int targetId, int dx, int dy) {
    Weapon wpn = g_player.weapon;
    string targetName = "Zombie";

    for (size_t i = 0; i < g_zombies.size(); i++) {
        if (g_zombies[i].id == targetId) {
            targetName = g_zombies[i].name;
            break;
        }
    }

    damageZombie(targetId, wpn.dmg, "Struck " + targetName);

    // Knockback check (e.g. Iron Mace)
    if (wpn.knockback) {
        for (size_t i = 0; i < g_zombies.size(); i++) {
            if (g_zombies[i].id == targetId) {
                int kx = g_zombies[i].x + dx;
                int ky = g_zombies[i].y + dy;
                if (isTileWalkable(kx, ky)) {
                    g_zombies[i].x = kx;
                    g_zombies[i].y = ky;
                    addLog(g_zombies[i].name + " is knocked back!");
                }
                break;
            }
        }
    }

    // Cleave check (e.g. Butcher Cleaver hits other adjacent zombies)
    if (wpn.cleave) {
        vector<int> adjIds;
        for (size_t i = 0; i < g_zombies.size(); i++) {
            if (g_zombies[i].id != targetId &&
                abs(g_zombies[i].x - g_player.x) <= 1 &&
                abs(g_zombies[i].y - g_player.y) <= 1) {
                adjIds.push_back(g_zombies[i].id);
            }
        }
        int cleaveDmg = max(1, wpn.dmg - 1);
        for (size_t i = 0; i < adjIds.size(); i++) {
            damageZombie(adjIds[i], cleaveDmg, "Cleaved adjacent enemy");
        }
    }
}

void fireRangedWeapon(int dx, int dy) {
    g_aimingMode = false;
    Weapon wpn = g_player.weapon;

    int cx = g_player.x;
    int cy = g_player.y;
    bool hitSomething = false;

    for (int step = 1; step <= wpn.range; step++) {
        cx += dx;
        cy += dy;

        if (cx < 0 || cy < 0 || cx >= MAP_WIDTH || cy >= MAP_HEIGHT) break;
        if (g_map[cy][cx] == TILE_WALL || g_map[cy][cx] == TILE_PILLAR) {
            break;
        }

        for (size_t i = 0; i < g_zombies.size(); i++) {
            if (g_zombies[i].x == cx && g_zombies[i].y == cy) {
                damageZombie(g_zombies[i].id, wpn.dmg, "Shot " + g_zombies[i].name);
                hitSomething = true;
                break;
            }
        }
        if (hitSomething) break;
    }

    if (!hitSomething) {
        addLog("You fire your " + wpn.name + " into the gloom.");
    }
}

void checkItemPickup() {
    for (size_t i = 0; i < g_items.size(); i++) {
        if (g_items[i].x == g_player.x && g_items[i].y == g_player.y) {
            Item item = g_items[i];

            if (item.kind == "heart") {
                int healed = min(2, g_player.maxHp - g_player.hp);
                g_player.hp = min(g_player.maxHp, g_player.hp + 2);
                g_items.erase(g_items.begin() + i);
                if (healed > 0) {
                    addLog("Consumed Rotten Heart (+" + to_string(healed) + " HP).");
                } else {
                    addLog("Consumed Rotten Heart (Already at Full HP).");
                }
            } else if (item.kind == "lantern") {
                g_player.sight += 1;
                g_items.erase(g_items.begin() + i);
                addLog("Refilled lantern! Sight radius increased to " + to_string(g_player.sight) + ".");
            } else if (item.kind == "weapon") {
                // Swap current weapon onto the dungeon floor
                Weapon oldWeapon = g_player.weapon;
                g_player.weapon = item.weaponData;

                g_items[i].glyph = oldWeapon.glyph;
                g_items[i].name = oldWeapon.name;
                g_items[i].weaponData = oldWeapon;

                addLog("Equipped " + g_player.weapon.name + " (" +
                       to_string(g_player.weapon.dmg) + " DMG) - " + g_player.weapon.desc);
            }
            return;
        }
    }
}

void hurtPlayer(int dmg, const string& msg) {
    g_player.hp = max(0, g_player.hp - dmg);
    addLog(msg + " (-" + to_string(dmg) + " HP)");
    if (g_player.hp <= 0) {
        g_isGameOver = true;
    }
}

void moveZombieTowardPlayer(Zombie& z) {
    int dx = (g_player.x > z.x) ? 1 : ((g_player.x < z.x) ? -1 : 0);
    int dy = (g_player.y > z.y) ? 1 : ((g_player.y < z.y) ? -1 : 0);

    vector<pair<int, int>> candidates;
    if (dx != 0) candidates.push_back({z.x + dx, z.y});
    if (dy != 0) candidates.push_back({z.x, z.y + dy});

    // Prefer step that minimizes Euclidean distance to player
    if (candidates.size() == 2) {
        double d0 = getDistance(candidates[0].first, candidates[0].second, g_player.x, g_player.y);
        double d1 = getDistance(candidates[1].first, candidates[1].second, g_player.x, g_player.y);
        if (d1 < d0) {
            swap(candidates[0], candidates[1]);
        }
    }

    for (size_t i = 0; i < candidates.size(); i++) {
        if (isTileWalkable(candidates[i].first, candidates[i].second)) {
            z.x = candidates[i].first;
            z.y = candidates[i].second;
            return;
        }
    }
}

void processZombiesTurn() {
    for (size_t i = 0; i < g_zombies.size(); i++) {
        if (g_isGameOver) break;

        Zombie& z = g_zombies[i];
        double distToPlayer = getDistance(z.x, z.y, g_player.x, g_player.y);

        if (g_visible[z.y][z.x] || distToPlayer <= 4.0) {
            z.alerted = true;
        }
        if (!z.alerted) continue;

        // Brute moves only on odd turns
        if (z.speed == 0.5 && (g_turn % 2 == 0)) {
            continue;
        }

        // Runner gets 2 actions on odd turns
        int actions = (z.speed == 2.0 && (g_turn % 2 == 1)) ? 2 : 1;

        for (int a = 0; a < actions; a++) {
            if (g_isGameOver) break;
            double d = getDistance(z.x, z.y, g_player.x, g_player.y);

            // Spitter Ranged Bile Attack
            if (z.type == "spitter" && d <= z.range && d > 1.5 &&
                hasLineOfSight(z.x, z.y, g_player.x, g_player.y)) {
                if (z.cooldown <= 0) {
                    hurtPlayer(z.dmg, z.name + " spits corrosive bile!");
                    z.cooldown = 2;
                    break;
                } else {
                    z.cooldown--;
                }
            }

            // Adjacent Melee Attack
            if (abs(z.x - g_player.x) + abs(z.y - g_player.y) == 1) {
                hurtPlayer(z.dmg, z.name + " claws you!");
                break;
            }

            // Otherwise advance toward player
            moveZombieTowardPlayer(z);
        }
    }
}

// --- BLACK & WHITE CONSOLE RENDERER ---
// (Structured cleanly so individual mvaddch() calls can replace cout later)
void renderGame() {
    // Clear terminal screen (ANSI escape code, works on Linux/macOS/modern Windows)
    cout << "\033[2J\033[H";

    // Top HUD Bar
    cout << "====================================================================\n";
    cout << " CRYPT OF THE ROT  |  FLOOR: " << g_floor
         << "  |  TURN: " << g_turn
         << "  |  KILLS: " << g_kills << "\n";

    string hearts = "";
    for (int i = 0; i < g_player.hp; i++) hearts += "H";
    for (int i = g_player.hp; i < g_player.maxHp; i++) hearts += "_";

    string wpnMode = g_player.weapon.isRanged
        ? ("RNG:" + to_string(g_player.weapon.range))
        : "MELEE";

    cout << " HP: [" << hearts << "] (" << g_player.hp << "/" << g_player.maxHp << ")"
         << "  |  SIGHT: " << g_player.sight
         << "  |  WPN: [" << g_player.weapon.glyph << "] " << g_player.weapon.name
         << " (" << g_player.weapon.dmg << " DMG, " << wpnMode << ")\n";
    cout << "====================================================================\n";

    // Build character buffer for the map viewport
    char screenBuf[MAP_HEIGHT][MAP_WIDTH];

    for (int y = 0; y < MAP_HEIGHT; y++) {
        for (int x = 0; x < MAP_WIDTH; x++) {
            bool isVis = g_visible[y][x];
            bool isExp = g_explored[y][x];

            // Unseen fog of war = blank space
            if (!isVis && !isExp) {
                screenBuf[y][x] = ' ';
                continue;
            }

            int tile = g_map[y][x];
            if (tile == TILE_WALL) {
                screenBuf[y][x] = '#';
            } else if (tile == TILE_PILLAR) {
                screenBuf[y][x] = 'O';
            } else if (tile == TILE_RUBBLE) {
                screenBuf[y][x] = '^';
            } else if (tile == TILE_STAIRS) {
                screenBuf[y][x] = '>';
            } else {
                // Active sight shows '.' floor dots; explored memory shows ',' dimly
                screenBuf[y][x] = isVis ? '.' : ',';
            }
        }
    }

    // Draw Items (shown if currently visible OR previously explored)
    for (size_t i = 0; i < g_items.size(); i++) {
        int ix = g_items[i].x;
        int iy = g_items[i].y;
        if (g_visible[iy][ix] || g_explored[iy][ix]) {
            screenBuf[iy][ix] = g_items[i].glyph;
        }
    }

    // Draw Zombies (ONLY shown inside active line of sight!)
    for (size_t i = 0; i < g_zombies.size(); i++) {
        int zx = g_zombies[i].x;
        int zy = g_zombies[i].y;
        if (g_visible[zy][zx]) {
            screenBuf[zy][zx] = g_zombies[i].glyph;
        }
    }

    // Draw Aiming Crosshairs if Aiming Ranged Weapon
    if (g_aimingMode) {
        int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int d = 0; d < 4; d++) {
            for (int s = 1; s <= g_player.weapon.range; s++) {
                int tx = g_player.x + dirs[d][0] * s;
                int ty = g_player.y + dirs[d][1] * s;
                if (tx < 0 || ty < 0 || tx >= MAP_WIDTH || ty >= MAP_HEIGHT) break;
                if (g_map[ty][tx] == TILE_WALL || g_map[ty][tx] == TILE_PILLAR) break;
                if (screenBuf[ty][tx] == '.') {
                    screenBuf[ty][tx] = '+';
                }
            }
        }
    }

    // Draw Player '@'
    screenBuf[g_player.y][g_player.x] = '@';

    // Print Map + Side Legend
    vector<string> sideLegend = {
        " LEGEND:",
        "  @  You",
        "  z  Shambler (2 HP)",
        "  r  Runner (Fast)",
        "  S  Spitter (Ranged)",
        "  Z  Brute (2 DMG)",
        "  +  Rotten Heart",
        "  *  Lantern (+Sight)",
        "  >  Trapdoor Exit",
        "  # / O  Wall / Pillar",
        "  ^  Rubble"
    };

    for (int y = 0; y < MAP_HEIGHT; y++) {
        cout << " ";
        for (int x = 0; x < MAP_WIDTH; x++) {
            cout << screenBuf[y][x];
        }
        if (y < static_cast<int>(sideLegend.size())) {
            cout << "  " << sideLegend[y];
        }
        cout << "\n";
    }

    cout << "--------------------------------------------------------------------\n";
    if (g_aimingMode) {
        cout << " [AIMING MODE] Enter W/A/S/D to fire, or F again to cancel!\n";
    } else {
        cout << " Controls: [W/A/S/D] Move/Attack | [F] Aim Ranged | [.] Wait | [Q] Quit\n";
    }
    cout << "--------------------------------------------------------------------\n";

    // Print Chronicle Log
    for (size_t i = 0; i < g_messageLog.size(); i++) {
        cout << " " << g_messageLog[i] << "\n";
    }
    cout << flush;
}

// --- MAIN TURN & INPUT LOOP ---
int main() {
    srand(static_cast<unsigned int>(time(nullptr)));

    // Initialize Player
    g_player.hp = 6;
    g_player.maxHp = 6;
    g_player.sight = 4;
    g_player.weapon = WEAPON_CATALOG[0];

    addLog("You descend into the dark crypt. Darkness presses in...");
    generateFloor();

    while (!g_isGameOver) {
        renderGame();

        cout << "\n Command > ";
        string input;
        if (!(cin >> input)) break;

        char cmd = static_cast<char>(tolower(input[0]));

        if (cmd == 'q') {
            cout << "\nYou abandon the crypt.\n";
            return 0;
        }

        if (cmd == 'f') {
            if (!g_player.weapon.isRanged) {
                addLog("Your " + g_player.weapon.name + " is melee! Bump enemies to attack.");
            } else {
                g_aimingMode = !g_aimingMode;
            }
            continue;
        }

        if (cmd == '.') {
            if (g_aimingMode) {
                g_aimingMode = false;
                continue;
            }
            addLog("You hold your breath in the shadows...");
            g_turn++;
            computeFOV();
            processZombiesTurn();
            computeFOV();
            continue;
        }

        int dx = 0;
        int dy = 0;
        if (cmd == 'w') dy = -1;
        else if (cmd == 's') dy = 1;
        else if (cmd == 'a') dx = -1;
        else if (cmd == 'd') dx = 1;
        else {
            addLog("Unknown command. Use W, A, S, D, F, ., or Q.");
            continue;
        }

        // If aiming ranged weapon, fire in chosen direction
        if (g_aimingMode) {
            fireRangedWeapon(dx, dy);
            g_turn++;
            computeFOV();
            processZombiesTurn();
            computeFOV();
            continue;
        }

        int nx = g_player.x + dx;
        int ny = g_player.y + dy;
        if (nx < 0 || ny < 0 || nx >= MAP_WIDTH || ny >= MAP_HEIGHT) continue;

        // Check if bumping a zombie -> Melee attack
        int targetZombieId = -1;
        for (size_t i = 0; i < g_zombies.size(); i++) {
            if (g_zombies[i].x == nx && g_zombies[i].y == ny) {
                targetZombieId = g_zombies[i].id;
                break;
            }
        }

        if (targetZombieId != -1) {
            meleeAttack(targetZombieId, dx, dy);
            g_turn++;
            computeFOV();
            processZombiesTurn();
            computeFOV();
            continue;
        }

        // Check wall/obstacle collision
        int tile = g_map[ny][nx];
        if (tile == TILE_WALL || tile == TILE_PILLAR || tile == TILE_RUBBLE) {
            addLog("Blocked by stone.");
            continue;
        }

        // Move player
        g_player.x = nx;
        g_player.y = ny;

        // Check pickups
        checkItemPickup();

        // Check trapdoor descent
        if (tile == TILE_STAIRS) {
            g_floor++;
            addLog("You drop through the trapdoor to Floor " + to_string(g_floor) + "!");
            generateFloor();
            continue;
        }

        // End player turn
        g_turn++;
        computeFOV();
        processZombiesTurn();
        computeFOV();
    }

    // Final Game Over screen
    renderGame();
    cout << "\n====================================================================\n";
    cout << " YOU SUCCUMBED TO THE ROT!\n";
    cout << " Reached Floor " << g_floor << " | Survived " << g_turn
         << " turns | Zombies Purged: " << g_kills << "\n";
    cout << "====================================================================\n";

    return 0;
}