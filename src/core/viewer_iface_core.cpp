// Terminal UI and dashboard rendering using primitive parameters
//Name: Ayyan Shehzad
//Roll No: i262638
//Project: The Last Train
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

//Shows Energy, Time, Score, trips and the inventory of the player
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
	int i;

	cout << endl;
	cout << "------------------------------------------------" << endl;
	cout << " Location: F" << playerFloor + 1 << "-R" << playerRoom + 1;
	cout << "   Energy: " << energy << "/" << MAX_ENERGY;
	cout << "   Time: " << time << "/" << MAX_TIME << endl;
	cout << " Score: " << score;
	cout << "   Emergency lift trips: " << emergencyTripsLeft << endl;

	//Inventory
	cout << " Inventory: ";
	if (inventoryCount == 0)
	{
		cout << "empty";
	}
	for (i = 0; i < inventoryCount && i < MAX_INVENTORY_CAPACITY; i++)
	{
		if (i > 0)
		{
			cout << ", ";
		}
		if (inventory[i] == ENT_CABINET_TRAIN_KEY)
        {
	        cout << "[" << inventory[i] << "] Train Key";
        }
        else
        {
	        cout << "[" << inventory[i] << "] " << getEntityName(inventory[i]);
        }
	}
	cout << endl;
	cout << "------------------------------------------------" << endl;
}

//Shows the name of the room and the items that can be seen in it
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
	int i;
	bool hidden_clue;
	const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] = {
		{"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
		{"Lounge", "Archive", "Lab", "Meeting Room"},
		{"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
		{"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
		{"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
	};

	//Validation
	if (floor < 0 || floor >= NUM_FLOORS || room < 0 || room >= ROOMS_PER_FLOOR)
	{
		return;
	}
	if (entityCount < 0 || entityCount > MAX_ENTITIES_PER_ROOM)
	{
		return;
	}

	cout << "You are in F" << floor + 1 << "-R" << room + 1 << ": " << roomNames[floor][room] << endl;

	//Clue digits stay hidden until the room is inspected
	hidden_clue = false;
	for (i = 0; i < entityCount; i++)
	{
		if (roomEntities[floor][room][i] == ENT_CLUE_4 || roomEntities[floor][room][i] == ENT_CLUE_2 || roomEntities[floor][room][i] == ENT_CLUE_7)
		{
			hidden_clue = true;
		}
		else
		{
			cout << "  You see: [" << roomEntities[floor][room][i] << "] " << getEntityName(roomEntities[floor][room][i]) << endl;
		}
	}
	if (hidden_clue == true)
	{
		cout << "  Something here needs a closer look. Try 'inspect'." << endl;
	}
	if (entityCount == 0)
	{
		cout << "  The room looks empty." << endl;
	}
}

//Draws the building, the room of the player is shown in brackets
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
	int floor, room;
	const char* links[NUM_FLOORS][ROOMS_PER_FLOOR - 1] = {
		{"W", "L1", "D"},
		{"D", "L1", "D"},
		{"L", "W", "D"},
		{"W", "#", "D"},
		{"D", "D", "W"}
	};

	printHeader("BUILDING MAP");
	for (floor = NUM_FLOORS - 1; floor >= 0; floor--)
	{
		cout << " F" << floor + 1 << "  ";
		for (room = 0; room < ROOMS_PER_FLOOR; room++)
		{
			if (floor == playerFloor && room == playerRoom)
			{
				cout << "[R" << room + 1 << "]";
			}
			else
			{
				cout << " R" << room + 1 << " ";
			}
			if (room < ROOMS_PER_FLOOR - 1)
			{
				cout << "-" << links[floor][room] << "-";
			}
		}
		cout << endl;
	}
	cout << endl;
	cout << " [ ] = you   D door   W window   L locked door   # wall" << endl;
	cout << " S1: F1-R1 <-> F2-R1   S2: F2-R1 <-> F3-R1   S3: F4-R1 <-> F5-R1" << endl;
	cout << " L1: F1 and F2, rooms R2/R3   L2: F2-R4, F4-R4, F5-R4" << endl;
}

//Shows which objectives are done
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
	int i;
	const char* names[NUM_OBJECTIVES] = {
		"Master Key collected", "Clue Digit 4 found", "Clue Digit 2 found", "Clue Digit 7 found",
		"Cabinet unlocked", "Train Key acquired", "Fuse collected", "Fuse installed",
		"Lift Pass collected", "Lift 2 active", "Passenger rescued", "Cat Carrier collected",
		"Cat secured", "Train prepared", "Mission won", "Mission failed"
	};

	printHeader("OBJECTIVES");
	//The last objective (Mission failed) is not shown during play
	for (i = 0; i < NUM_OBJECTIVES - 1; i++)
	{
		if (objectives[i] == true)
		{
			cout << " [X] " << names[i] << endl;
		}
		else
		{
			cout << " [ ] " << names[i] << endl;
		}
	}
}