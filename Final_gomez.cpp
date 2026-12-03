//  -  Silent Woods text adventure
//
// Uses: enums, parallel arrays, a 2D array, functions, and a game loop.
//
// Compile and run:
//   g++ -std=c++17 -Wall -Wextra m6lbonus_Gomez.cpp -o adv
//   ./adv

#include <cctype>
#include <iostream>
#include <string>
using namespace std;

enum Direction {
    NORTH,
    EAST,
    SOUTH,
    WEST,
    NUM_DIRECTIONS
};

const string DIR_NAMES[NUM_DIRECTIONS] = {"north", "east", "south", "west"};
const string DIR_SHORT[NUM_DIRECTIONS] = {"n", "e", "s", "w"};

enum Room {
    FOGGY_TRAIL,
    ROTTING_CABIN,
    STONE_WELL,
    RUSTED_GATE,
    OUTSIDE,
    NUM_ROOMS
};

enum Item {
    FLASHLIGHT,
    KEY,
    NUM_ITEMS
};

const int IN_INVENTORY = -1;

// Find and display any items in the current room
void findItemsInRoom(int room, const string itemNames[], const int itemRoom[]) {
    for (int i = 0; i < NUM_ITEMS; i++) {
        if (itemRoom[i] == room) {
            cout << "You find a " << itemNames[i]
                 << " here. (Type 'take " << itemNames[i] << "')" << endl;
        }
    }
}

// Pick up an item if it is in the current room
void pickUpItem(string target, int room, const string itemNames[], int itemRoom[]) {
    if (target == "keys") target = "key";
    if (target == "light") target = "flashlight";

    for (int i = 0; i < NUM_ITEMS; i++) {
        if (itemNames[i] == target && itemRoom[i] == room) {
            itemRoom[i] = IN_INVENTORY;
            cout << "You picked up the " << itemNames[i] << "." << endl;
            return;
        }
    }
    cout << "There is no " << target << " here." << endl;
}

int main() {
    string roomNames[NUM_ROOMS] = {
        "Foggy Trail",
        "Rotting Cabin",
        "Stone Well",
        "Rusted Gate",
        "Empty Road"
    };

    string roomDescriptions[NUM_ROOMS] = {
        "Thick white fog swallows the pine trees. Static hisses softly from a pocket radio.",
        "Peeling planks lean over damp floorboards. Something scraped the glass, then went still.",
        "A crumbling stone well sits in dead grass. The radio static spikes near the dark rim.",
        "A chain-link gate wrapped in rusted iron bars the path north into blinding fog.",
        "Your flashlight cuts through the haze as the rusted lock snaps open. The static fades."
    };

    string itemNames[NUM_ITEMS] = {"flashlight", "key"};
    int itemRoom[NUM_ITEMS] = {STONE_WELL, ROTTING_CABIN};

    int connections[NUM_ROOMS][NUM_DIRECTIONS];
    for (int i = 0; i < NUM_ROOMS; i++) {
        for (int j = 0; j < NUM_DIRECTIONS; j++) {
            connections[i][j] = -1;
        }
    }

    connections[FOGGY_TRAIL][NORTH]   = RUSTED_GATE;
    connections[FOGGY_TRAIL][EAST]    = ROTTING_CABIN;
    connections[FOGGY_TRAIL][WEST]    = STONE_WELL;
    connections[ROTTING_CABIN][WEST]  = FOGGY_TRAIL;
    connections[STONE_WELL][EAST]     = FOGGY_TRAIL;
    connections[RUSTED_GATE][SOUTH]   = FOGGY_TRAIL;
    connections[RUSTED_GATE][NORTH]   = OUTSIDE;

    int currentRoom = FOGGY_TRAIL;
    bool running = true;

    cout << "=== THROUGH THE FOG ===" << endl;
    cout << "Commands: north/n, east/e, south/s, west/w, take/pick up <item>, inv, quit" << endl;

    while (running) {
        cout << "\n[" << roomNames[currentRoom] << "]" << endl;
        cout << roomDescriptions[currentRoom] << endl;
        findItemsInRoom(currentRoom, itemNames, itemRoom);

        cout << "Exits: ";
        bool first = true;
        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            if (connections[currentRoom][d] != -1) {
                if (!first) cout << ", ";
                cout << DIR_NAMES[d];
                first = false;
            }
        }
        cout << endl;

        string cmd;
        cout << "\n> ";
        if (!getline(cin, cmd)) break;

        size_t start = cmd.find_first_not_of(" \t\r\n");
        if (start == string::npos) continue;
        cmd = cmd.substr(start, cmd.find_last_not_of(" \t\r\n") - start + 1);
        for (char& c : cmd) {
            c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
        }

        // Check movement
        int dir = -1;
        for (int d = 0; d < NUM_DIRECTIONS; d++) {
            if (cmd == DIR_NAMES[d] || cmd == DIR_SHORT[d]) {
                dir = d;
                break;
            }
        }

        if (dir != -1) {
            if (connections[currentRoom][dir] == -1) {
                cout << "The fog is too thick to go that way." << endl;
            } else if (currentRoom == RUSTED_GATE && dir == NORTH) {
                if (itemRoom[KEY] != IN_INVENTORY) {
                    cout << "The padlock is rusted shut. You need a key." << endl;
                } else if (itemRoom[FLASHLIGHT] != IN_INVENTORY) {
                    cout << "The gate opens, but it's pitch black beyond the trees. Find a flashlight." << endl;
                } else {
                    currentRoom = OUTSIDE;
                    cout << "\n[" << roomNames[currentRoom] << "]" << endl;
                    cout << roomDescriptions[currentRoom] << endl;
                    cout << "\n=== YOU ESCAPED THE WOODS ===" << endl;
                    running = false;
                }
            } else {
                currentRoom = connections[currentRoom][dir];
            }
        } else if (cmd.rfind("take ", 0) == 0) {
            pickUpItem(cmd.substr(5), currentRoom, itemNames, itemRoom);
        } else if (cmd.rfind("pick up ", 0) == 0) {
            pickUpItem(cmd.substr(8), currentRoom, itemNames, itemRoom);
        } else if (cmd.rfind("grab ", 0) == 0) {
            pickUpItem(cmd.substr(5), currentRoom, itemNames, itemRoom);
        } else if (cmd.rfind("get ", 0) == 0) {
            pickUpItem(cmd.substr(4), currentRoom, itemNames, itemRoom);
        } else if (cmd == "inv" || cmd == "inventory" || cmd == "i") {
            cout << "Inventory: ";
            bool any = false;
            for (int i = 0; i < NUM_ITEMS; i++) {
                if (itemRoom[i] == IN_INVENTORY) {
                    if (any) cout << ", ";
                    cout << itemNames[i];
                    any = true;
                }
            }
            if (!any) cout << "empty";
            cout << endl;
        } else if (cmd == "quit" || cmd == "q") {
            running = false;
        } else {
            cout << "Unknown command." << endl;
        }
    }

    cout << "\nThe fog closes in behind you." << endl;
    return 0;
}