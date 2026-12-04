/**
*  yrpp-spawner – player-count extension: observer (spectator) sidebar with a card per player.
*
*  The engine keeps the observer cards in eleven int[8] tables inside the sidebar object
*  (MouseClass 0x87F7E8 + 0x53AC .. 0x550B, i.e. 0x884B94 .. 0x884CF3), count at 0x884CF8:
*    T0 house, T1 kills (sum of two 20-int arrays), T2 units alive, T3 money, T4 colour scheme,
*    T5..T10 ladder stats (game mode 4 only).
*  Init_IO (0x6A558D..0x6A5830) fills at most 8, and the strip update (0x6A904B..0x6A9251)
*  walks the tables with a fixed 0x20 stride, so neither can simply be widened.
*
*  Here the tables live in the DLL with SPAWNER_MAX_PLAYERS entries; both loops are done in
*  C++ (same logic as the engine, including the spawner's "show AI" and "no LightGrey for
*  observers" rules), and the card drawing (0x6AA0AA..0x6AA3C3) reads the new tables.
*  The strip's scroll logic already uses the count at 0x884CF8, so cards beyond the visible
*  ones are reached with the sidebar scroll buttons.
*/

#include <Spawner/Spawner.Config.h>

#include <HouseClass.h>
#include <ColorScheme.h>
#include <Utilities/Debug.h>
#include <Utilities/Macro.h>
#include <Utilities/PatchSet.h>

#include "Observers.Sidebar.h"

bool ShowHouseOnObserverSidebar(HouseClass* pHouse); // Observers.cpp

namespace
{
	constexpr int Slots = SPAWNER_MAX_PLAYERS;
	constexpr int Stats = 6; // T5..T10

	struct Tables
	{
		HouseClass* House[Slots + 1]; // + terminator, as the engine writes one past the last card
		int Kills[Slots];
		int Units[Slots];
		int Money[Slots];
		ColorScheme* Color[Slots];
		int Stat[Stats][Slots];
	};

	Tables Cards {};
	bool Enabled = false;

	// engine data and helpers
	int& CardCount() { return *reinterpret_cast<int*>(0x884CF8); }
	bool& StatsDirty() { return *reinterpret_cast<bool*>(0x884CF4); }
	int SessionGameMode() { return *reinterpret_cast<int*>(0xA8B238); }
	const char* const GreyScheme = reinterpret_cast<const char*>(0x822728);

	template <typename T>
	T& Field(HouseClass* p, int offset) { return *reinterpret_cast<T*>(reinterpret_cast<char*>(p) + offset); }

	ColorScheme* FindScheme(const char* name, int shades)
	{
		return reinterpret_cast<ColorScheme* (__fastcall*)(const char*, int)>(0x68CA50)(name, shades);
	}

	int KillsOf(HouseClass* p)
	{
		int sum = 0;
		for (int i = 0; i < 20; ++i)
			sum += Field<int>(p, 0x53E4 + i * 4) + Field<int>(p, 0x5438 + i * 4);
		return sum;
	}

	int UnitsOf(HouseClass* p)
	{
		return Field<int>(p, 0x2F8) + Field<int>(p, 0x2F4) + Field<int>(p, 0x2F0) + Field<int>(p, 0x2E8);
	}

	int MoneyOf(HouseClass* p)
	{
		void* const pItf = reinterpret_cast<char*>(p) + 0x24; // IHouse
		auto const fn = (*reinterpret_cast<int(__stdcall***)(void*)>(pItf))[6];
		const int money = fn(pItf);
		return money < 0 ? 0 : money;
	}

	// colour of a card; observers keep their own colour (spawner rule, see Observers.cpp)
	ColorScheme* ColorOf(HouseClass* p)
	{
		if (Field<bool>(p, 0x1F5))
			return FindScheme(GreyScheme, 1);

		return ColorScheme::Array.Items[Field<int>(p, 0x16054)];
	}

	// ladder statistics (game mode 4): fills T5..T10, returns false if there are none
	bool ReadStats(HouseClass* p, int slot)
	{
		void* const pSrc = reinterpret_cast<char*>(p) + 0x1602A;
		auto const pStats = reinterpret_cast<char*>(reinterpret_cast<void* (__fastcall*)(void*, void*)>(0x77DA50)(pSrc, nullptr));
		if (!pStats)
			return false;

		constexpr int offsets[Stats] = { 0x1C, 0x10, 0x08, 0x0C, 0x20, 0x30 };
		for (int s = 0; s < Stats; ++s)
			Cards.Stat[s][slot] = *reinterpret_cast<int*>(pStats + offsets[s]);

		reinterpret_cast<void(__cdecl*)(void*)>(0x7C8B3D)(pStats);
		return true;
	}

	void Fill(int slot, HouseClass* p)
	{
		Cards.House[slot] = p;
		Cards.Kills[slot] = KillsOf(p);
		Cards.Units[slot] = UnitsOf(p);
		Cards.Money[slot] = MoneyOf(p);
		Cards.Color[slot] = ColorOf(p);

		for (int s = 0; s < Stats; ++s)
			Cards.Stat[s][slot] = 0;

		if (SessionGameMode() == 4)
			ReadStats(p, slot);
	}
}

namespace ObserverSidebar
{
	bool Apply()
	{
		auto const at = [](const void* p) { return reinterpret_cast<DWORD>(p); };

		// card drawing: mov reg, [ebp*4 + table]  (disp32 at +3)
		PatchSet patches("ObserverSidebar");
		patches
			.Dword(0x6AA0AA + 3, 0x884B94, at(Cards.House))
			.Dword(0x6AA30A + 3, 0x884BB4, at(Cards.Kills))
			.Dword(0x6AA321 + 3, 0x884BD4, at(Cards.Units))
			.Dword(0x6AA338 + 3, 0x884BF4, at(Cards.Money))
			.Dword(0x6AA353 + 3, 0x884C14, at(Cards.Color))
			.Dword(0x6AA2F0 + 3, 0x884C34, at(Cards.Stat[0]))
			.Dword(0x6AA3C3 + 3, 0x884C34, at(Cards.Stat[0]));

		if (!patches.Apply())
			return false;

		Enabled = true;
		Debug::Log("[Spawner] ObserverSidebar: %d cards\n", Slots);
		return true;
	}
}

// SidebarClass::Init_IO, observer cards (replaces 0x6A558D..0x6A5830, at most 8 cards there).
// edi = sidebar, card count at [edi+0x5510] already 0.
DEFINE_HOOK(0x6A558D, SidebarClass_InitIO_ObserverCards, 0x6)
{
	if (!Enabled)
		return 0;

	Cards = {};
	int count = 0;

	for (int i = 0; i < HouseClass::Array.Count && count < Slots; ++i)
	{
		HouseClass* const p = HouseClass::Array.Items[i];
		if (p && ShowHouseOnObserverSidebar(p))
			Fill(count++, p);
	}

	CardCount() = count;
	return 0x6A5830;
}

// StripClass::AI, observer cards: refresh the numbers, redraw if any changed
// (replaces 0x6A904B..0x6A9251, which walks the 8-entry tables with a 0x20 stride).
DEFINE_HOOK(0x6A904B, StripClass_AI_ObserverCards, 0x5)
{
	if (!Enabled)
		return 0;

	bool changed = false;
	const bool dirty = StatsDirty();

	for (int slot = 0; slot < CardCount() && slot < Slots; ++slot)
	{
		HouseClass* const p = Cards.House[slot];
		if (!p)
			continue;

		if (dirty && SessionGameMode() == 4 && ReadStats(p, slot))
			changed = true;

		const int kills = KillsOf(p);
		const int units = UnitsOf(p);
		const int money = MoneyOf(p);
		ColorScheme* const color = ColorOf(p);

		if (kills != Cards.Kills[slot] || units != Cards.Units[slot]
			|| money != Cards.Money[slot] || color != Cards.Color[slot])
		{
			changed = true;
			Cards.Kills[slot] = kills;
			Cards.Units[slot] = units;
			Cards.Money[slot] = money;
			Cards.Color[slot] = color;
		}
	}

	if (changed)
		R->ref_Stack<bool>(0x13) = true;

	R->EBX(0);
	return 0x6A9251; // clears 0x884CF4, then redraws if [esp+0x13]
}
