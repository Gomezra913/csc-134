/*
csc-134
gold
Gomez.R
*/

// m6lab2_0002.cpp  -  Text adventure starter, version 2
//
// You will use: enums, arrays, parallel arrays, a 2D array, and a game loop.
//
// HOW TO READ THE COMMENTS
//   EDIT:  change this line to make the game your own.
//   KEEP:  the game needs this line as it is.
//   TRY:   a question. Predict the answer. Then run the program to check.
//   AI:    reserved for you. Use it to cite AI help, as the assignment says.
//
// Compile and run:
//   g++ -std=c++17 -Wall -Wextra m6lab2_0002.cpp -o adv
//   ./adv

#include <cctype>
#include <iostream>
#include <string>
using namespace std;

// ============================================================
// PART 1: ENUMS (names for numbers)
// ============================================================

enum Direction {
    NORTH,
    EAST,
    SOUTH,
    WEST,
    GETOUT,
    NUM_DIRECTIONS
};

const string DIRECTION_NAMES[NUM_DIRECTIONS] = {
    "north", "east", "south", "west", "get out"
};

const string DIRECTION_SHORT[NUM_DIRECTIONS] = {
    "n", "e", "s", "w", "out"
};

enum Room {
    ENTRANCE_HALL,
    LIBRARY,
    KITCHEN,
    GARDEN,
    BASEMENT,
    STUDY,
    WINDOW,
    EXIT,
    NUM_ROOMS
};

enum Item {
    KEY,
    ROPE,
    NUM_ITEMS
};

const int IN_INVENTORY = -1;

int main() {
    // ============================================================
    // PART 2: ROOM & ITEM DATA (parallel arrays)
    // ============================================================

    string roomNames[NUM_ROOMS] = {
        "Entrance Hall",
        "Library",
        "Kitchen",
        "Garden",
        "Basement",
        "Study",
        "Window Alcove",
        "Outside"
    };

    string roomDescriptions[NUM_ROOMS] = {
        "A grand entrance hall with a dusty chandelier hanging above.",
        "Walls lined with ancient books. The air smells of old paper.",
        "A spacious kitchen with an old stove and wooden counter.",
        "An overgrown garden with stone pathways and a small fountain.",
        "A dark, damp basement with cobwebs in the corners.",
        "A large study with a mahogany desk and bookshelves. There is a window to the east where you might escape.",
        "A tall window overlooking the grounds. It's an exit to freedom, but it's locked and a high fall.",
        "You unlock the window, tie off the rope, and climb safely down to the grass. You escaped!"
    };

    string itemNames[NUM_ITEMS] = {
        "key",
        "rope"
    };

    int itemRoom[NUM_ITEMS] = {
        GARDEN,
        BASEMENT
    };

    // ============================================================
    // PART 3: THE MAP (a 2D array)
    // connections[from_room][direction] holds the room you reach.
    // The value -1 means "no exit".
    // ============================================================

    int connections[NUM_ROOMS][NUM_DIRECTIONS];

    for (int i = 0; i < NUM_ROOMS; i++) {
        for (int j = 0; j < NUM_DIRECTIONS; j++) {
            connections[i][j] = -1;
        }
    }

    connections[ENTRANCE_HALL][NORTH] = LIBRARY;
    connections[ENTRANCE_HALL][EAST]  = KITCHEN;
    connections[ENTRANCE_HALL][WEST]  = GARDEN;
    connections[LIBRARY][SOUTH]       = ENTRANCE_HALL;
    connections[LIBRARY][EAST]        = STUDY;
    connections[KITCHEN][SOUTH]       = BASEMENT;
    connections[KITCHEN][WEST]        = ENTRANCE_HALL;
    connections[GARDEN][EAST]         = ENTRANCE_HALL;
    connections[BASEMENT][NORTH]      = KITCHEN;
    connections[STUDY][WEST]          = LIBRARY;
    connections[STUDY][EAST]          = WINDOW;
    connections[WINDOW][WEST]         = STUDY;
    connections[WINDOW][GETOUT]       = EXIT;

    // ============================================================
    // PART 4: GAME STATE
    // ============================================================

    int currentRoom = ENTRANCE_HALL;
    bool gameRunning = true;

    cout << "=== ESCAPE THE MANOR ===" << endl;
    cout << "Type a direction (north/n, east/e, south/s, west/w, get out/out)," << endl;
    cout << "'take <item>' (or pick up/grab/get), 'inventory', 'help', or 'quit'." << endl;

    // ============================================================
    // PART 5: THE GAME LOOP
    // ============================================================

    while (gameRunning) {
        // Step 1: show the room, items, and exits.
        cout << "\nYou are in the " << roomNames[currentRoom] << "." << endl;
        cout << roomDescriptions[currentRoom] << endl;

        for (int i = 0; i < NUM_ITEMS; i++) {
            if (itemRoom[i] == currentRoom) {
                cout << "You see a " << itemNames[i]
                     << " here. (Type 'take " << itemNames[i]
                     << "' to pick it up)" << endl;
            }
        }

        cout << "Exits: ";
        bool hasExits = false;
        for (int dir = 0; dir < NUM_DIRECTIONS; dir++) {
            if (connections[currentRoom][dir] != -1) {
                if (hasExits) {
                    cout << ", ";
                }
                cout << DIRECTION_NAMES[dir];
                hasExits = true;
            }
        }
        if (!hasExits) {
            cout << "none";
        }
        cout << endl;

        
        string command;
        cout << "\nWhat would you like to do? ";
        if (!getline(cin, command)) {
            break;  // Input ended (Ctrl+D)
        }

        // Trim leading/trailing whitespace
        size_t start = command.find_first_not_of(" \t\r\n");
        if (start == string::npos) {
            continue;
        }
        size_t end = command.find_last_not_of(" \t\r\n");
        command = command.substr(start, end - start + 1);

        // Convert to lowercase so NORTH / Get Out work
        for (size_t i = 0; i < command.size(); i++) {
            command[i] = static_cast<char>(
                tolower(static_cast<unsigned char>(command[i]))
            );
        }

        // Step 3: act on the command.
        int chosenDir = -1;
        for (int dir = 0; dir < NUM_DIRECTIONS; dir++) {
            if (command == DIRECTION_NAMES[dir] || command == DIRECTION_SHORT[dir]) {
                chosenDir = dir;
                break;
            }
        }

        if (chosenDir != -1) {
            if (connections[currentRoom][chosenDir] == -1) {
                cout << "You can't go that way." << endl;
            } else if (currentRoom == WINDOW && chosenDir == GETOUT) {
                if (itemRoom[KEY] != IN_INVENTORY) {
                    cout << "The window latch is locked. You need a key to open it." << endl;
                } else if (itemRoom[ROPE] != IN_INVENTORY) {
                    cout << "You unlock the window, but it's way too high to jump. Find a rope first." << endl;
                } else {
                    currentRoom = connections[currentRoom][chosenDir];
                    cout << "\n" << roomDescriptions[currentRoom] << endl;
                    cout << "\n=== YOU WIN! ===" << endl;
                    gameRunning = false;
                }
            } else {
                currentRoom = connections[currentRoom][chosenDir];
            }
        } else if (command == "take" || command == "pick up" || command == "grab" || command == "get") {
            cout << "Pick up what? (Example: take key)" << endl;
        } else if (command.rfind("take ", 0) == 0 ||
                   command.rfind("pick up ", 0) == 0 ||
                   command.rfind("grab ", 0) == 0 ||
                   command.rfind("get ", 0) == 0) {
            string target;
            if (command.rfind("pick up ", 0) == 0) {
                target = command.substr(8);
            } else if (command.rfind("get ", 0) == 0) {
                target = command.substr(4);
            } else {
                target = command.substr(5);  // "take " or "grab "
            }

            size_t targetStart = target.find_first_not_of(" \t");
            if (targetStart != string::npos) {
                target = target.substr(targetStart);
            }

            if (target == "keys") {
                target = "key";
            }

            bool found = false;
            for (int i = 0; i < NUM_ITEMS; i++) {
                if (itemNames[i] == target && itemRoom[i] == currentRoom) {
                    itemRoom[i] = IN_INVENTORY;
                    cout << "You picked up the " << itemNames[i] << "." << endl;
                    found = true;
                    break;
                }
            }
            if (!found) {
                cout << "There is no " << target << " here." << endl;
            }
        } else if (command == "inventory" || command == "inv" || command == "i") {
            cout << "Inventory: ";
            bool hasItem = false;
            for (int i = 0; i < NUM_ITEMS; i++) {
                if (itemRoom[i] == IN_INVENTORY) {
                    if (hasItem) {
                        cout << ", ";
                    }
                    cout << itemNames[i];
                    hasItem = true;
                }
            }
            if (!hasItem) {
                cout << "empty";
            }
            cout << endl;
        } else if (command == "help" || command == "h") {
            cout << "Commands: north (n), east (e), south (s), west (w), get out (out)," << endl;
            cout << "          take/pick up/grab/get <item>, inventory (i), quit (q)." << endl;
        } else if (command == "quit" || command == "q") {
            gameRunning = false;
        } else {
            cout << "Unknown command. Type 'help' to see available commands." << endl;
        }
    }

    cout << "\nSEE YOU NEXT TIME!" << endl;
    return 0;
}