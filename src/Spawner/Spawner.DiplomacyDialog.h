#pragma once

// Player-count extension: one row per player in the in-game diplomacy dialog (resource 0x73)
// and a "chat enabled" flag per player (was 8 bytes at 0xA8D108).
class DiplomacyDialog
{
public:
	static bool Apply();
};
