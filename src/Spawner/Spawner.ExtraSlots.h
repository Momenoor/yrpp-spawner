/**
*  yrpp-spawner – player-count extension: AI players 9..SPAWNER_MAX_PLAYERS
*
*  The engine keeps AI player setup in GameModeOptionsClass::AISlots, five int[8]
*  arrays inside a global struct, so they cannot be enlarged in place.
*  AI slots 9 and above are stored here instead, and ScenarioClass::AssignHouses is
*  made to run its own AI-house loop a second time over them (see the .cpp).
*/

#pragma once
#include "Spawner.Config.h"

struct ExtraAISlot
{
	int Difficulty = -1;
	int Country    = -1;
	int Color      = -1;
	int Start      = -1;
	int Ally       = -1;
};

class ExtraSlots
{
public:
	static constexpr int Count = SPAWNER_MAX_PLAYERS - SPAWNER_ENGINE_SLOTS;

	// Index 0 here == player slot SPAWNER_ENGINE_SLOTS (the 9th player).
	static ExtraAISlot Slots[Count];

	static void Clear();
	static int  NumUsed();
};
