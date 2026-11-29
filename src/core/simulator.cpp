//Name: Abdul Wasay and Ayyan Shehzad
//Roll No: i262566 and i262638
//Project: The Last Train
// Modular simulation loop and command handlers using primitive variables
#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <fstream>
using namespace std;

const char* const SAVE_FILE = "./out/savegame.txt";
const char* const SUMMARY_FILE = "./out/game_summary.txt";
const int EMERGENCY_TRIPS = 3; //trips given by the Emergency Access Card

// small helpers made static to avoid being intercepted by the rest or the header files.

//Splits "move F1-R2" into the word "move" and the rest "F1-R2"
static void splitCommand(char* line, char* cmd, char* arg)
{
int i = 0, j = 0;

trimWhitespace(line);
while (line[i] != '\0' && line[i] != ' ' && line[i] != '\t' && j < MAX_NAME_LEN - 1)
{
cmd[j] = line[i];
i++;
j++;
}
cmd[j] = '\0';

//A very long word is cut, the rest of that word is skipped
while (line[i] != '\0' && line[i] != ' ' && line[i] != '\t')
{
i++;
}
while (line[i] == ' ' || line[i] == '\t')
{
i++;
}

j = 0;
while (line[i] != '\0')
{
arg[j] = line[i];
i++;
j++;
}
arg[j] = '\0';
trimWhitespace(arg);

//Turning the capital letters of the command into small letters
i = 0;
while (cmd[i] != '\0')
{
if (cmd[i] >= 'A' && cmd[i] <= 'Z')
{
cmd[i] = cmd[i] + ('a' - 'A');
}
i++;
}
}

//Reads a room name like F3-R2 and gives back the array indexes (2 and 1)
static bool parseRoomId(const char* text, int& floor, int& room)
{
if (text == nullptr)
{
return false;
}
//The checks stop at the first wrong character, so the word is never read past its end
if ((text[0] != 'F' && text[0] != 'f') || text[1] < '1' || text[1] > '5' || text[2] != '-' ||
(text[3] != 'R' && text[3] != 'r') || text[4] < '1' || text[4] > '4' || text[5] != '\0')
{
return false;
}
floor = text[1] - '1';
room = text[4] - '1';
return true;
}

//Gives the position of an item in the room list, -1 if it is not there
static int findEntity(const char* ents, int count, char symbol)
{
int i;

for (i = 0; i < count && i < MAX_ENTITIES_PER_ROOM; i++)
{
if (ents[i] == symbol)
{
return i;
}
}
return -1;
}

//Takes an item out of a room list and closes the gap (ents points to one room of roomEntities)
static bool removeEntity(char* ents, int& count, char symbol)
{
int i, position;

position = findEntity(ents, count, symbol);
if (position == -1)
{
return false;
}
for (i = position; i < count - 1; i++)
{
ents[i] = ents[i + 1];
}
count--;
ents[count] = ENT_NONE;
return true;
}

//Prints the list of commands
static void printHelp()
{
printHeader("COMMANDS");
cout << " move F<floor>-R<room>     e.g. move F1-R2" << endl;
	cout << " inspect                   search the room (finds clue digits)" << endl;
	cout << " collect <symbol>          e.g. collect <" << endl;
	cout << " use <symbol>              e.g. use %" << endl;
	cout << " unlock <code>             open the cabinet" << endl;
	cout << " look / map / goals        show room, building, objectives" << endl;
	cout << " save / load / quit        save, resume, save and leave" << endl;
}

//---------------- command handlers ----------------

//Moves the player to a neighbouring room if the link allows it
bool handleMoveCommand(int targetFloor, int targetRoom,
int& currentFloor, int& currentRoom,
int& energy, int& time,
const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
int& emergencyTripsLeft, bool lift2Operational)
{
char connType;
int costEnergy, costTime;
bool normalLift2;

//Validation (a rejected move costs nothing)
if (targetFloor < 0 || targetFloor >= NUM_FLOORS || targetRoom < 0 || targetRoom >= ROOMS_PER_FLOOR)
{
cout << "That room does not exist." << endl;
return false;
}
if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, connType))
{
cout << "There is no way to go directly from ";
cout << "F" << currentFloor + 1 << "-R" << currentRoom + 1;
cout << " to ";
cout << "F" << targetFloor + 1 << "-R" << targetRoom + 1;
cout << "." << endl;
return false;
}
if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount, emergencyTripsLeft, lift2Operational))
{
if (connType == CONN_LOCKED_DOOR)
{
cout << "The door is locked. You need the Master Key." << endl;
}
else
{
cout << "Lift 2 is not working. Repair it (Fuse + Lift Pass) or use the Emergency Access Card." << endl;
}
return false;
}

//Cost depends on the kind of link
if (connType == CONN_WINDOW)
{
costEnergy = COST_MOVE_WINDOW_ENERGY;
costTime = COST_MOVE_WINDOW_TIME;
}
else if (connType == '1' || connType == '2')
{
costEnergy = COST_MOVE_LIFT_ENERGY;
costTime = COST_MOVE_LIFT_TIME;
}
else
{
costEnergy = COST_MOVE_ORDINARY_ENERGY;
costTime = COST_MOVE_ORDINARY_TIME;
}

//Lift 2 uses an emergency trip when it is not working normally
if (connType == '2')
{
normalLift2 = (lift2Operational && hasItem(inventory, inventoryCount, ENT_LIFT_PASS));
if (!normalLift2)
{
emergencyTripsLeft--;
cout << "Emergency trip used. Trips left: " << emergencyTripsLeft << endl;
}
}

applyResourceDelta(energy, time, costEnergy, costTime);
currentFloor = targetFloor;
currentRoom = targetRoom;
cout << "You move to ";
cout << "F" << currentFloor + 1 << "-R" << currentRoom + 1;
cout << "." << endl;
return true;
}

//Searches the room, lists what is there and discovers the clue digits
bool handleInspectCommand(int currentFloor, int currentRoom,
int& energy, int& time,
const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCount,
bool objectives[NUM_OBJECTIVES], int& score)
{
const char* ents;
int i, clue;

if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR)
{
return false;
}
if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
{
return false;
}

applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
ents = roomEntities[currentFloor][currentRoom];

cout << "You search ";
cout << "F" << currentFloor + 1 << "-R" << currentRoom + 1;
cout << "..." << endl;

if (entityCount == 0)
{
cout << "There is nothing here." << endl;
return true;
}

for (i = 0; i < entityCount; i++)
{
cout << " [" << ents[i] << "] " << getEntityName(ents[i]) << endl;

//Finding out if this item is a clue digit
clue = -1;
if (ents[i] == ENT_CLUE_4)
{
clue = OBJ_CLUE_4;
}
else if (ents[i] == ENT_CLUE_2)
{
clue = OBJ_CLUE_2;
}
else if (ents[i] == ENT_CLUE_7)
{
clue = OBJ_CLUE_7;
}

if (clue != -1 && objectives[clue] == false)
{
objectives[clue] = true;
applyScoreDelta(score, SCORE_CLUE_FOUND);
cout << " -> Clue digit " << ents[i] << " discovered! (+" << SCORE_CLUE_FOUND << ")" << endl;
}
}
return true;
}

//Picks an item up from the current room
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
int& energy, int& time, int& score,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int& entityCount,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES])
{
char* ents;

if (currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR)
{
return false;
}
ents = roomEntities[currentFloor][currentRoom];

if (itemSymbol == ENT_NONE || findEntity(ents, entityCount, itemSymbol) == -1)
{
cout << "There is no such item here. Use 'inspect' to see what is in the room." << endl;
return false;
}

//Clue digits are found by inspecting, they cannot be picked up
if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7)
{
cout << "Clue digits cannot be picked up, they are found by inspecting the room." << endl;
return false;
}

//Items that work at once (they are not put in the inventory, so no pickup cost)
if (itemSymbol == ENT_ENERGY_PACK)
{
applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy." << endl;
removeEntity(ents, entityCount, itemSymbol);
return true;
}
else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
{
applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy." << endl;
removeEntity(ents, entityCount, itemSymbol);
return true;
}
else if (itemSymbol == ENT_OBSERVATION_TOKEN)
{
applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time." << endl;
removeEntity(ents, entityCount, itemSymbol);
return true;
}

//Only these items can be carried
if (itemSymbol != ENT_MASTER_KEY && itemSymbol != ENT_FUSE && itemSymbol != ENT_LIFT_PASS &&
itemSymbol != ENT_MEDICAL_KIT && itemSymbol != ENT_EMERGENCY_CARD && itemSymbol != ENT_CAT_CARRIER)
{
cout << "You cannot pick up the " << getEntityName(itemSymbol) << "." << endl;
return false;
}
if (!addItem(inventory, inventoryCount, itemSymbol))
{
cout << "Your inventory is full." << endl;
return false;
}

removeEntity(ents, entityCount, itemSymbol);
applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

if (itemSymbol == ENT_MASTER_KEY)
{
objectives[OBJ_MASTER_KEY] = true;
applyScoreDelta(score, SCORE_KEY_COLLECT);
}
else if (itemSymbol == ENT_FUSE)
{
objectives[OBJ_FUSE_COLLECTED] = true;
}
else if (itemSymbol == ENT_LIFT_PASS)
{
objectives[OBJ_LIFT_PASS] = true;
applyScoreDelta(score, SCORE_LIFT_PASS);
}
else if (itemSymbol == ENT_CAT_CARRIER)
{
objectives[OBJ_CAT_CARRIER] = true;
}

cout << "You picked up: " << getEntityName(itemSymbol) << "." << endl;
return true;
}

//Uses an item carried in the inventory at the right place
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES])
{
if (!hasItem(inventory, inventoryCount, itemSymbol))
{
cout << "You are not carrying that item." << endl;
return false;
}

if (itemSymbol == ENT_MEDICAL_KIT)
{
//Passenger is in F4-R1
if (currentFloor != 3 || currentRoom != 0)
{
cout << "Nobody here needs treatment." << endl;
return false;
}
removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
objectives[OBJ_PASSENGER_RESCUED] = true;
applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "You treat the Injured Passenger. Passenger rescued! (+" << SCORE_RESCUE_PASSENGER << ")" << endl;
return true;
}
else if (itemSymbol == ENT_CAT_CARRIER)
{
//Cat is in F3-R3
if (currentFloor != 2 || currentRoom != 2)
{
cout << "There is no cat here." << endl;
return false;
}
removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
objectives[OBJ_CAT_SECURED] = true;
applyScoreDelta(score, SCORE_SECURE_CAT);
applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "The Cat is safe in the carrier. Cat secured! (+" << SCORE_SECURE_CAT << ")" << endl;
return true;
}
else if (itemSymbol == ENT_FUSE)
{
//Control Panel is in F3-R4
if (currentFloor != 2 || currentRoom != 3)
{
cout << "There is no Control Panel here." << endl;
return false;
}
if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
{
cout << "The fuse cannot be installed." << endl;
return false;
}
applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "Fuse installed. Lift 2 is working! (+" << SCORE_INSTALL_FUSE << ")" << endl;
return true;
}
else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
{
//Train is prepared at F5-R2 and needs both rescues
if (currentFloor != 4 || currentRoom != 1)
{
cout << "The train is at the Boarding Platform (F5-R2)." << endl;
return false;
}
if (objectives[OBJ_PASSENGER_RESCUED] == false || objectives[OBJ_CAT_SECURED] == false)
{
cout << "You cannot leave yet. Rescue the Passenger and secure the Cat first." << endl;
return false;
}
objectives[OBJ_TRAIN_PREPARED] = true;
objectives[OBJ_MISSION_WON] = true;
applyScoreDelta(score, SCORE_PREPARE_TRAIN);
applyScoreDelta(score, SCORE_MISSION_VICTORY);
applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
cout << "Train prepared and boarded! (+" << SCORE_PREPARE_TRAIN << ", +" << SCORE_MISSION_VICTORY << ")" << endl;
return true;
}

cout << "That item cannot be used like that." << endl;
return false;
}

//Opens the cabinet in F5-R1 with the code. The caller gives the Train Key and takes the use cost
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
bool objectives[NUM_OBJECTIVES], int& score,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int& entityCount)
{
char* ents;

if (code == nullptr || currentFloor < 0 || currentFloor >= NUM_FLOORS || currentRoom < 0 || currentRoom >= ROOMS_PER_FLOOR)
{
return false;
}
ents = roomEntities[currentFloor][currentRoom];

if (findEntity(ents, entityCount, ENT_CABINET_TRAIN_KEY) == -1 || objectives[OBJ_CABINET_UNLOCKED] == true)
{
cout << "There is no locked cabinet here." << endl;
return false;
}
if (code[0] == '\0')
{
cout << "Usage: unlock <code>" << endl;
return false;
}
if (objectives[OBJ_CLUE_4] == false || objectives[OBJ_CLUE_2] == false || objectives[OBJ_CLUE_7] == false)
{
cout << "You have not found all the clue digits yet." << endl;
return false;
}
if (!verifyCabinetCode(code, objectives))
{
cout << "Wrong code. The cabinet stays locked." << endl;
return false;
}

removeEntity(ents, entityCount, ENT_CABINET_TRAIN_KEY);
objectives[OBJ_CABINET_UNLOCKED] = true;
objectives[OBJ_TRAIN_KEY] = true;
applyScoreDelta(score, SCORE_CABINET_UNLOCK);
applyScoreDelta(score, SCORE_TRAIN_KEY);
cout << "Click! Cabinet unlocked. Train Key acquired! (+" << SCORE_CABINET_UNLOCK + SCORE_TRAIN_KEY << ")" << endl;
return true;
}

//The game ends on victory, or when Energy or Time reaches 0
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
if (objectives[OBJ_MISSION_WON] == true)
{
return true;
}
return (energy <= 0 || time <= 0);
}

//---------------- save / resume ----------------

//Loads savegame.txt into temporary variables first, so a bad file never damages the running game
static bool resumeSavedGame(int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
int tFloor, tRoom, tEnergy, tTime, tScore, tCount, tTrips;
int i, f, r, s;
char tInv[MAX_INVENTORY_CAPACITY];
bool tObj[NUM_OBJECTIVES];
char tEnts[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

if (!loadGameStateFromFile(SAVE_FILE, tFloor, tRoom, tEnergy, tTime, tScore,
tInv, tCount, tObj, tTrips, tEnts, tCounts))
{
return false;
}

playerFloor = tFloor;
playerRoom = tRoom;
energy = tEnergy;
time = tTime;
score = tScore;
inventoryCount = tCount;
emergencyTripsLeft = tTrips;
for (i = 0; i < MAX_INVENTORY_CAPACITY; i++)
{
inventory[i] = tInv[i];
}
for (i = 0; i < NUM_OBJECTIVES; i++)
{
objectives[i] = tObj[i];
}
for (f = 0; f < NUM_FLOORS; f++)
{
for (r = 0; r < ROOMS_PER_FLOOR; r++)
{
entityCounts[f][r] = tCounts[f][r];
for (s = 0; s < MAX_ENTITIES_PER_ROOM; s++)
{
roomEntities[f][r][s] = tEnts[f][r][s];
}
}
}
return true;
}

//---------------- main loop ----------------

//Reads one line of input, returns false when the input has ended
static bool readLine(char* line)
{
cin.getline(line, MAX_LINE_LEN);
if (cin.eof() && line[0] == '\0')
{
return false;
}
if (cin.fail() && !cin.eof())
{
//Line was too long, throw the rest of it away
cin.clear();
cin.ignore(10000, '\n');
line[0] = '\0';
}
return true;
}

void runSimulation(int& playerFloor, int& playerRoom,
int& energy, int& time, int& score,
char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
char line[MAX_LINE_LEN];
char cmd[MAX_NAME_LEN];
char arg[MAX_LINE_LEN];
int targetFloor, targetRoom;
bool running, quitRequested, resumed, ok;
ifstream probe;

running = true;
quitRequested = false;
resumed = false;

//Offering to continue an earlier session
probe.open(SAVE_FILE);
if (probe.is_open())
{
probe.close();
cout << "A saved game was found. Resume it? (y/n): ";
if (!readLine(line))
{
return;
}
trimWhitespace(line);
if (line[0] == 'y' || line[0] == 'Y')
{
if (resumeSavedGame(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
objectives, emergencyTripsLeft, roomEntities, entityCounts))
{
resumed = true;
cout << "Game resumed." << endl;
}
else
{
cout << "The save file is damaged. Starting a new game." << endl;
}
}
}

//Choosing the starting room (when initial-state.txt says PLAYER_SELECTS)
while (!resumed && !validateStartingRoom(playerFloor, playerRoom, horizontalConn))
{
cout << "Choose your starting room (F1-R1 to F5-R4): ";
if (!readLine(line))
{
return;
}
trimWhitespace(line);
if (!parseRoomId(line, targetFloor, targetRoom))
{
cout << "Invalid room name. Example: F1-R1" << endl;
}
else if (!validateStartingRoom(targetFloor, targetRoom, horizontalConn))
{
cout << "That room has no way out. Choose another room." << endl;
}
else
{
playerFloor = targetFloor;
playerRoom = targetRoom;
}
}

printHelp();
renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor][playerRoom]);

while (running)
{
renderDashboard(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, emergencyTripsLeft);
cout << "> ";

if (!readLine(line))
{
cout << endl << "Input ended. Leaving the game." << endl;
quitRequested = true;
running = false;
}
else
{
splitCommand(line, cmd, arg);

if (cmd[0] == '\0')
{
//Empty line, nothing to do
}
else if (stringEquals(cmd, "move"))
{
if (!parseRoomId(arg, targetFloor, targetRoom))
{
cout << "Use: move F<floor>-R<room> (example: move F1-R2)" << endl;
}
else if (handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom, energy, time,
horizontalConn, inventory, inventoryCount, emergencyTripsLeft,
objectives[OBJ_LIFT2_ACTIVE]))
{
renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor][playerRoom]);
}
}
else if (stringEquals(cmd, "inspect"))
{
handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities,
entityCounts[playerFloor][playerRoom], objectives, score);
}
else if (stringEquals(cmd, "collect"))
{
if (arg[0] == '\0')
{
cout << "Use: collect <symbol> (example: collect <)" << endl;
}
else
{
ok = handleCollectCommand(arg[0], playerFloor, playerRoom, energy, time, score, roomEntities,
entityCounts[playerFloor][playerRoom], inventory, inventoryCount, objectives);
//The Emergency Access Card gives its trips as soon as it is picked up
if (ok && arg[0] == ENT_EMERGENCY_CARD)
{
emergencyTripsLeft = EMERGENCY_TRIPS;
cout << "Lift 2 emergency trips available: " << emergencyTripsLeft << endl;
}
}
}
else if (stringEquals(cmd, "use"))
{
if (arg[0] == '\0')
{
cout << "Use: use <symbol> (example: use %)" << endl;
}
else
{
handleUseCommand(arg[0], playerFloor, playerRoom, energy, time, score,
inventory, inventoryCount, objectives);
}
}
else if (stringEquals(cmd, "unlock"))
{
ok = handleUnlockCabinetCommand(arg, playerFloor, playerRoom, objectives, score, roomEntities,
entityCounts[playerFloor][playerRoom]);
if (ok)
{
//The Train Key goes in the inventory (it keeps the cabinet symbol) and opening costs one action
addItem(inventory, inventoryCount, ENT_CABINET_TRAIN_KEY);
applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
}
}
else if (stringEquals(cmd, "look"))
{
renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor][playerRoom]);
}
else if (stringEquals(cmd, "map"))
{
renderAsciiBuilding(playerFloor, playerRoom);
}
else if (stringEquals(cmd, "goals"))
{
renderObjectivesChecklist(objectives);
}
else if (stringEquals(cmd, "help"))
{
printHelp();
}
else if (stringEquals(cmd, "save"))
{
if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory,
inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
{
cout << "Game saved." << endl;
}
else
{
cout << "Could not write " << SAVE_FILE << endl;
}
}
else if (stringEquals(cmd, "load"))
{
if (resumeSavedGame(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
objectives, emergencyTripsLeft, roomEntities, entityCounts))
{
cout << "Game loaded." << endl;
renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[playerFloor][playerRoom]);
}
else
{
cout << "Could not load " << SAVE_FILE << endl;
}
}
else if (stringEquals(cmd, "quit"))
{
if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory,
inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
{
cout << "Game saved. Goodbye!" << endl;
}
else
{
cout << "Could not save the game. Goodbye!" << endl;
}
quitRequested = true;
running = false;
}
else
{
cout << "Unknown command. Type 'help' to see the commands." << endl;
}

if (checkEndConditions(energy, time, objectives))
{
running = false;
}
}
}

//Game over: write the final report (not written when the player only quits)
if (!quitRequested)
{
if (objectives[OBJ_MISSION_WON] == false)
{
objectives[OBJ_MISSION_FAILED] = true;
}
if (objectives[OBJ_MISSION_WON] == true)
{
printHeader("MISSION COMPLETE - VICTORY");
}
else
{
printHeader("MISSION FAILED - DEFEAT");
}
cout << "Final score: " << score << " Energy: " << energy << " Time: " << time << endl;
writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, objectives[OBJ_MISSION_WON]);
}
}