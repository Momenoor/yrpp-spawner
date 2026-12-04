/**
*  yrpp-spawner – player-count extension: multiplayer score dialog ("Skirmish Score") with one
*  row per player.
*
*  Dialog resource 0x108 (DLGTEMPLATEEX, proc 0x5C9B10, created by 0x5C9781 -> 0x622650).
*  Each row has a background band and five texts {name, kills, losses, built, score}; bands are
*  22 units apart from y=116. The proc already loops over all players (count at 0xA8D580),
*  but takes the control IDs from 8-row tables:
*    0x82FD5C  5 IDs per row (name, kills, losses, built, score)
*    0x82FE04  band ID per row
*
*  RowDialog rebuilds the dialog so all rows fit where 8 did (y=296); here the three
*  instructions that address the tables point at tables of SPAWNER_MAX_PLAYERS rows.
*  The band image helper 0x5CA110 knows indexes 0..9 (rows use row + 2, alternating images);
*  higher indexes get the image two below (set at the call site 0x5C9E60; Ares hooks 0x5CA110).
*/

#include "Spawner.ScoreDialog.h"
#include "Spawner.RowDialog.h"

#include <Utilities/Debug.h>
#include <Utilities/Macro.h>
#include <Utilities/PatchSet.h>

namespace
{
	constexpr int Rows = RowDialog::Rows;
	constexpr int OldRows = RowDialog::OldRows;

	enum Column { Band, Name, Kills, Losses, Built, Score, Columns };
	constexpr int Texts = 5; // name..score, interleaved per row in the game table

	constexpr DWORD OldIds[Columns * OldRows] = {
		0x78F, 0x792, 0x793, 0x794, 0x795, 0x796, 0x797, 0x798, // bands  (table 0x82FE04)
		0x411, 0x412, 0x413, 0x414, 0x415, 0x416, 0x417, 0x418, // name   (table 0x82FD5C, +0)
		0x419, 0x41A, 0x41B, 0x41C, 0x41D, 0x41E, 0x41F, 0x420, // kills  (+4)
		0x6A3, 0x6A4, 0x6A9, 0x6AC, 0x6AF, 0x6B2, 0x6B5, 0x6B8, // losses (+8)
		0x6A5, 0x6A7, 0x6AA, 0x6AD, 0x6B0, 0x6B3, 0x6B6, 0x6B9, // built  (+12)
		0x6A6, 0x6A8, 0x6AB, 0x6AE, 0x6B1, 0x6B4, 0x6B7, 0x6BA, // score  (+16)
	};

	RowDialog Dialog;
	DWORD TextIds[Rows * Texts]; // as at 0x82FD5C: per row name, kills, losses, built, score
	DWORD BandIds[Rows];
	DWORD OldTextIds[OldRows * Texts];
	bool Enabled = false;
}

bool ScoreDialog::Apply()
{
	for (int r = 0; r < OldRows; ++r)
		for (int t = 0; t < Texts; ++t)
			OldTextIds[r * Texts + t] = OldIds[(Name + t) * OldRows + r];

	const auto texts = reinterpret_cast<DWORD>(TextIds);

	PatchSet patches("ScoreDialog");
	patches
		.ExpectTable(0x82FD5C, OldTextIds, OldRows * Texts)
		.ExpectTable(0x82FE04, &OldIds[Band * OldRows], OldRows)
		.Dword(0x5C9DEC, 0x82FD60, texts + 4)                        // 005C9DE8  mov [esp+0x14], 0x82FD60  (row loop: kills of row 0)
		.Dword(0x5C9E4F, 0x82FE04, reinterpret_cast<DWORD>(BandIds)) // 005C9E4C  mov eax, [edx*4 + 0x82FE04] (row band)
		.Dword(0x5CA0A3, 0x82FD58, texts - 4);                       // 005CA0A0  mov eax, [ecx*4 + 0x82FD58] (WM_PAINT: score of last row)

	if (!patches.Apply())
		return false;

	RowDialog::Spec spec { "ScoreDialog", 0x108, 296, 0x7A0, Columns, OldIds };
	Dialog.Init(spec);
	Dialog.FillColumn(Band, BandIds);
	for (int r = 0; r < Rows; ++r)
		for (int t = 0; t < Texts; ++t)
			TextIds[r * Texts + t] = Dialog.Id(Name + t, r);

	Enabled = true;
	Debug::Log("[Spawner] ScoreDialog: %d rows\n", Rows);
	return true;
}

// Band image for score dialog rows: 0x5CA110(row + 2) knows indexes 0..9 and returns null
// above that (no band, no dark backdrop behind rows 9..). Ares hooks 0x5CA110 itself, so the
// index is changed at the call site instead.
// 005C9E60  mov eax, [esp+0x18]   ; row
// 005C9E64  lea ecx, [eax+2]
// 005C9E67  call 0x5CA110
DEFINE_HOOK(0x5C9E60, ScoreDialog_RowBand_ExtraRows, 0x7)
{
	const int row = R->Stack<int>(0x18);
	int index = row + 2;

	if (Enabled)
	{
		while (index >= 10) // keep the alternation of rows 7/8
			index -= 2;
	}

	R->EAX(row);
	R->ECX(index);
	return 0x5C9E67;
}
