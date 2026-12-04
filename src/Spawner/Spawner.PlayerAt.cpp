/**
*  yrpp-spawner – player-count extension: <Player @ I> .. <Player @ L>.
*
*  Map teams, triggers and object owners can name "the player at start X" as <Player @ A>..
*  <Player @ H>, house ids 4475..4482 (HouseClass::PlayerAtA..H). The engine handles them in
*  four small functions that list the eight letters one by one:
*    0x510FB0  name -> id          (INIClass::ReadHouse 0x475540)
*    0x510F60  id is a <Player @ X>
*    0x510ED0  id -> HouseClass*   (via ScenarioClass::HouseIndices[start], 16 entries)
*    0x510E10  id -> name          (INI writing)
*  Each hook below handles the ids after H (4483.. for start 9..SPAWNER_MAX_PLAYERS) and
*  leaves A..H to the original code.
*/

#include "Spawner.Config.h"

#include <HouseClass.h>
#include <ScenarioClass.h>
#include <Utilities/Macro.h>

#include <cstdio>
#include <cstring>
#include <iterator>

namespace
{
	constexpr int FirstId = HouseClass::PlayerAtA;
	constexpr int EngineLetters = 8;
	constexpr int Letters = SPAWNER_MAX_PLAYERS;
	static_assert(Letters <= static_cast<int>(sizeof(ScenarioClass::HouseIndices) / sizeof(int)), "HouseIndices too small");

	// start index (0-based) of an id handled here, or -1 (A..H and everything else)
	int ExtraStart(int id)
	{
		const int start = id - FirstId;
		return (start >= EngineLetters && start < Letters) ? start : -1;
	}

	void NameOf(int start, char* buffer, size_t size)
	{
		std::snprintf(buffer, size, "<Player @ %c>", 'A' + start);
	}
}

// name -> id. Nothing pushed yet at the hook; 0x510F51 is a bare 'ret'.
DEFINE_HOOK(0x510FB0, HouseClass_PlayerAtFromString_Extra, 0x5)
{
	auto const pName = R->ECX<const char*>();
	char name[16];

	for (int start = EngineLetters; pName && start < Letters; ++start)
	{
		NameOf(start, name, sizeof(name));
		if (!std::strcmp(pName, name))
		{
			R->EAX(FirstId + start);
			return 0x510F51;
		}
	}

	return 0;
}

// id is <Player @ X> (A..last letter). 0x510FA2 is 'ret'.
DEFINE_HOOK(0x510F60, HouseClass_IndexIsMP_Extra, 0x6)
{
	const int start = R->ECX<int>() - FirstId;
	R->EAX(start >= 0 && start < Letters ? 1 : 0);
	return 0x510FA2;
}

// id -> house. 0x510F51 is 'ret'.
DEFINE_HOOK(0x510ED0, HouseClass_FindByPlayerAt_Extra, 0x6)
{
	const int start = ExtraStart(R->ECX<int>());
	if (start < 0)
		return 0;

	HouseClass* pHouse = nullptr;
	if (ScenarioClass* const pScen = ScenarioClass::Instance)
	{
		const int idx = pScen->HouseIndices[start];
		if (idx >= 0 && idx < HouseClass::Array.Count)
			pHouse = HouseClass::Array.Items[idx];
	}

	R->EAX(pHouse);
	return 0x510F51;
}

// id -> name (edx = buffer, [esp+0xC] = size after the two pushes). 0x510EBF pops and returns.
DEFINE_HOOK(0x510E27, HouseClass_PlayerAtToString_Extra, 0x6)
{
	const int start = ExtraStart(R->ECX<int>());
	if (start < 0)
		return 0;

	const int size = R->EAX<int>();
	if (auto const pBuffer = R->EDX<char*>(); pBuffer && size > 0)
		NameOf(start, pBuffer, static_cast<size_t>(size));

	return 0x510EBF;
}
