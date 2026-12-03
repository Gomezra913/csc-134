1. Requirements Document
1.1 Project Overview
Through the Fog is a console-based, text-driven atmospheric escape game written in C++. The player is stranded in a dense, fog-covered forest with a static-filled pocket radio and must explore surrounding landmarks, collect essential tools, and unlock the northern gate to escape to the Empty Road.

1.2 Functional Requirements
World Navigation:

The game shall feature a connected 5-room map: Foggy Trail (start), Rotting Cabin, Stone Well, Rusted Gate, and Empty Road (exit).

The player shall move between connected rooms using cardinal directions (north/n, east/e, south/s, west/w).

Each turn shall display the current room's name, atmospheric description, any items present, and available exits.

Attempting to travel in an invalid direction shall display a feedback message ("The fog is too thick to go that way.") without crashing or changing rooms.

Item & Inventory System:

The game shall include at least two collectible items: a flashlight (located at the Stone Well) and a key (located in the Rotting Cabin).

Players shall be able to pick up items in their current room using natural command variations (take, pick up, grab, get) and common aliases (keys for key, light for flashlight).

Players shall be able to view their carried items at any time using inv, inventory, or i.

Input Processing:

All player input shall be case-insensitive and ignore leading or trailing whitespace.

Unrecognized inputs shall display "Unknown command." and prompt again.

Win & Exit Conditions:

Moving north from the Rusted Gate shall require both the key (to unlock the padlock) and the flashlight (to see past the trees). Missing either item shall display a specific hint.

Meeting both conditions shall move the player to the Empty Road, display the victory message, and terminate the game loop.

Players shall be able to exit the game at any time using quit or q.

1.3 Non-Functional Requirements
Portability: Written in standard C++ using only standard library headers (<iostream>, <string>, <cctype>) so it compiles and runs on any standard terminal without external dependencies.

Usability: Commands are listed at startup, and in-room item prompts explicitly show the player how to pick up items.

Reliability: Handles end-of-file (EOF) input gracefully without entering an infinite loop.

2. Preliminary Design Document
2.1 System Architecture & Data Structures
The current prototype uses a procedural, data-driven design inside main() supported by helper functions (findItemsInRoom and pickUpItem):

Enumerations (enum): Direction, Room, and Item provide readable integer indices and automatic array bounds (NUM_DIRECTIONS, NUM_ROOMS, NUM_ITEMS).

Parallel Arrays:

roomNames[] and roomDescriptions[] store room metadata.

itemNames[] and itemRoom[] track each item's current location, using the sentinel value IN_INVENTORY = -1 to represent collected items.

Adjacency Matrix: A 2D array connections[NUM_ROOMS][NUM_DIRECTIONS] maps valid room transitions (initialized to -1 for blocked paths).

2.2 World Map Layout
Plaintext
             [Empty Road] (Win)
                  ^
                  | (Requires Key + Flashlight)
            [Rusted Gate]
                  ^
                  |
[Stone Well] <-> [Foggy Trail] <-> [Rotting Cabin]
 (Flashlight)       (Start)             (Key)
2.3 Core Game Loop
Render State: Print current room name, description, items in room, and valid exits.

Read & Normalize Input: Capture full line via getline(), trim whitespace, and convert to lowercase.

Parse & Execute:

Match against movement arrays (DIR_NAMES, DIR_SHORT) and validate against connections[][] + win-condition checks at RUSTED_GATE.

Match against item-pickup prefixes (take , pick up , grab , get ).

Match against utility commands (inv/inventory/i, quit/q).

Loop Termination: Exit loop on win condition, quit, or EOF, then display closing text.

2.4 Planned Design Refinements (Next SDLC Phases)
Refactoring to Structs/Classes: Group room data (Room struct) and item data (Item struct) to replace parallel arrays as the map grows.

Expanded Gameplay: Add a help command, a look command, additional rooms/puzzles, or a radio-static hint mechanic.

Testing Plan: Verify edge cases (empty input, mixed-case commands, picking up already-collected items, attempting the gate with 0, 1, or 2 items).

3. Relevant Prompts Used
Prompt 1: "what is it asking me to do here" (used to break down the Canvas assignment expectations and SDLC deliverables).

Prompt 2: Shared the full C++ source code for Through the Fog and asked for help drafting the Requirements Document and Preliminary Design Document based on the existing implementation.