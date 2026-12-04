/**
*  yrpp-spawner – player-count extension: map [Header] NumberStartingPoints.
*
*  ScenarioClass keeps the [Header] start positions (preview data) in StartingPoints[8]
*  (+0x1140), directly followed by HouseIndices[16] (+0x1180, start -> house). The header
*  reader stores NumberStartingPoints unchecked and then reads Waypoint1..N into
*  StartingPoints, so a map whose header lists more than 8 starts overwrites HouseIndices[0..7]
*  -> wrong houses on starts 1-8, crash at 0x640F5C (loading screen start markers).
*
*  The real start waypoints ([Waypoints] 0..N) are not affected; only the header count is
*  capped at the size of StartingPoints.
*/

#include "Spawner.Config.h"

#include <ScenarioClass.h>
#include <Utilities/Debug.h>
#include <Utilities/Macro.h>

#include <iterator>

namespace
{
	void StoreHeaderStartCount(REGISTERS* R)
	{
		auto const pScen = R->ESI<ScenarioClass*>();
		int count = R->EAX<int>();
		constexpr int max = static_cast<int>(std::size(pScen->StartingPoints));

		if (count > max)
		{
			Debug::Log("[Spawner] Map [Header] NumberStartingPoints=%d, using %d (preview data only)\n", count, max);
			count = max;
		}

		pScen->NumberStartingPoints = count;
	}
}

// 00689E1D  mov [esi+0x113C], eax   ; NumberStartingPoints = ini.ReadInteger("Header", "NumberStartingPoints")
DEFINE_HOOK(0x689E1D, ScenarioClass_ReadHeaderA_ClampStarts, 0x6)
{
	StoreHeaderStartCount(R);
	return 0x689E23;
}

// 00689F40  mov [esi+0x113C], eax   ; same, second header reader
DEFINE_HOOK(0x689F40, ScenarioClass_ReadHeaderB_ClampStarts, 0x6)
{
	StoreHeaderStartCount(R);
	return 0x689F46;
}
