/**
*  yrpp-spawner – player-count extension: AI and human houses for players 9..SPAWNER_MAX_PLAYERS
*
*  How AI houses are created (ScenarioClass::AssignHouses, 0x687F10, gamemd 1.001):
*
*    0068814C  mov ecx, [AIPlayers]          ; loop count
*    00688158  mov ebx, offset AISlots.Countries
*    ...       body reads [ebx-20h] difficulty, [ebx] country, [ebx+20h] color,
*              [ebx+40h] start, [ebx+60h] ally, creates one HouseClass per slot
*    006882C2  add ebx, 4
*    006882C5  cmp ebx, offset AISlots.Colors ; hard stop after 8 slots
*    006882D1  push 160B8h                   ; <- first instruction after the loop
*
*  The loop body is reused unchanged: when the loop finishes we copy the extra
*  slots into the (now consumed) engine AISlots, set AIPlayers to their count and
*  jump back to 0x68814C. On the second arrival we restore the original data and
*  continue. The stack depth at 0x68814C and 0x6882D1 is identical (same frame,
*  ebx/ebp already pushed), and nothing after the loop depends on register state.
*/

#include "Spawner.ExtraSlots.h"
#include <Utilities/Debug.h>
#include <Utilities/Macro.h>

#include <GameModeOptionsClass.h>
#include <SessionClass.h>

#include <algorithm>
#include <cstring>
#include <cwchar>

ExtraAISlot ExtraSlots::Slots[ExtraSlots::Count];

void ExtraSlots::Clear()
{
	for (auto& slot : Slots)
		slot = ExtraAISlot();
}

int ExtraSlots::NumUsed()
{
	int n = 0;
	for (const auto& slot : Slots)
	{
		if (slot.Country != -1 && slot.Country != -3)
			++n;
	}
	return n;
}

/*
*  Human houses (same function, first loop):
*
*    00687F72  mov  bl, [esp+eax+24h]   ; "node already has a house" flag, bool[8] on the stack
*    00687F76  test bl, bl
*    00687F78  jnz  00687F8F            ; skip used node
*    00687F7A  ...                      ; candidate: pick unused node with the lowest value at +53h
*    00687FA3  mov  byte ptr [esp+eax+28h], 1   ; mark picked node (+4: a push happened)
*
*  Nodes 8 and above would index past the 8-byte array into the name buffer at [esp+2Ch].
*  The flags are moved to HumanUsed[] below; the stack bytes are left untouched.
*/
namespace
{
	bool HumanUsed[SPAWNER_MAX_PLAYERS];
}

DEFINE_HOOK(0x687F10, ScenarioClass_AssignHouses_ResetHumanFlags, 0x5)
{
	std::memset(HumanUsed, 0, sizeof(HumanUsed));
	return 0;
}

DEFINE_HOOK(0x687F72, ScenarioClass_AssignHouses_ReadHumanFlag, 0x6)
{
	GET(const int, nodeIndex, EAX);

	const bool used = nodeIndex < 0 || nodeIndex >= SPAWNER_MAX_PLAYERS || HumanUsed[nodeIndex];
	return used ? 0x687F8F : 0x687F7A;
}

/*
*  The engine gives human houses out in ascending node colour; on equal colours the node
*  that comes first in this machine's node list wins. The node list starts with the local
*  player, so with a repeated colour (possible with more than 8 humans) each
*  machine builds a different house order -> desync from frame 0.
*
*    00687F63  or  edx, -1                    ; best colour
*    00687F66  mov dword ptr [esp+10h], -1    ; best node
*    ...       loop over nodes (0x687F72..0x687F95)
*    00687F97  mov eax, [esp+10h]             ; picked node
*
*  Same pick, but ties are broken by player name, which every machine agrees on.
*/
DEFINE_HOOK(0x687F63, ScenarioClass_AssignHouses_PickHuman, 0xB)
{
	enum { Picked = 0x687F97 };

	int best = -1;
	const auto& nodes = NodeNameType::Array;
	const int count = std::min(nodes.Count, SPAWNER_MAX_PLAYERS);
	for (int i = 0; i < count; ++i)
	{
		if (HumanUsed[i])
			continue;

		const auto pNode = nodes.Items[i];
		if (best < 0)
		{
			best = i;
			continue;
		}

		const auto pBest = nodes.Items[best];
		if (pNode->Color < pBest->Color
			|| (pNode->Color == pBest->Color && wcscmp(pNode->Name, pBest->Name) < 0))
		{
			best = i;
		}
	}

	R->Stack<int>(0x10, best);
	return Picked;
}

DEFINE_HOOK(0x687FA3, ScenarioClass_AssignHouses_SetHumanFlag, 0x5)
{
	GET(const int, nodeIndex, EAX);

	if (nodeIndex >= 0 && nodeIndex < SPAWNER_MAX_PLAYERS)
		HumanUsed[nodeIndex] = true;

	return 0x687FA8;
}

namespace
{
	bool InSecondPass = false;
	AISlotsStruct SavedSlots;
	int SavedAIPlayers = 0;
}

DEFINE_HOOK(0x6882D1, ScenarioClass_AssignHouses_ExtraAISlots, 0x5)
{
	auto& options = GameModeOptionsClass::Instance;

	if (InSecondPass)
	{
		std::memcpy(&options.AISlots, &SavedSlots, sizeof(AISlotsStruct));
		options.AIPlayers = SavedAIPlayers;
		InSecondPass = false;

		Debug::Log("[Spawner] ExtraSlots: second AI pass done, engine AISlots restored\n");
		return 0;
	}

	const int used = ExtraSlots::NumUsed();
	if (used == 0)
		return 0;

	std::memcpy(&SavedSlots, &options.AISlots, sizeof(AISlotsStruct));
	SavedAIPlayers = options.AIPlayers;

	auto& slots = options.AISlots;
	for (int i = 0; i < SPAWNER_ENGINE_SLOTS; ++i)
	{
		slots.Difficulties[i] = -1;
		slots.Countries[i]    = -1;
		slots.Colors[i]       = -1;
		slots.Starts[i]       = -1;
		slots.Allies[i]       = -1;
	}

	int dst = 0;
	for (const auto& extra : ExtraSlots::Slots)
	{
		if (extra.Country == -1 || extra.Country == -3)
			continue;

		slots.Difficulties[dst] = extra.Difficulty;
		slots.Countries[dst]    = extra.Country;
		slots.Colors[dst]       = extra.Color;
		slots.Starts[dst]       = extra.Start;
		slots.Allies[dst]       = extra.Ally;
		++dst;
	}

	options.AIPlayers = used;
	InSecondPass = true;

	Debug::Log("[Spawner] ExtraSlots: creating %d extra AI house(s) in a second AssignHouses pass\n", used);
	return 0x68814C;
}
