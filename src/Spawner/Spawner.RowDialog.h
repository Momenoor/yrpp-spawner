#pragma once

#include "Spawner.Config.h"

#include <windows.h>
#include <vector>

// Player-count extension, reusable part: a Win32 dialog of the game with one row per player,
// laid out for 8 players.
//
// Given the control IDs of rows 0..7 for each column, RowDialog gives the dialog
// SPAWNER_MAX_PLAYERS rows when the game creates it:
//   - the row step is reduced as far as needed so the last row ends above `Bottom`
//     (dialog units; controls taller than the step are made as tall as the step);
//   - rows 8.. are copies of row 7 with new control IDs: NewIdBase + (row - 8) * Columns + column.
// Each dialog's own code must still point the game at ID tables built from Id(column, row).
// Nothing in here depends on the number of players.
class RowDialog
{
public:
	static constexpr int Rows = SPAWNER_MAX_PLAYERS;
	static constexpr int OldRows = 8;
	static constexpr DWORD NoId = 0xFFFFFFFF;

	struct Spec
	{
		const char* Name;      // for the log
		int DialogId;          // resource ID
		short Bottom;          // rows must end at or above this y (dialog units)
		DWORD NewIdBase;       // first control ID for rows 8..; must be unused in the dialog
		int Columns;
		const DWORD* OldIds;   // [column * OldRows + row]; NoId where that cell has no control
	};

	// Copies the IDs, assigns the new ones and registers the dialog with the creation hooks.
	void Init(const Spec& spec);

	DWORD Id(int column, int row) const { return Ids[column * Rows + row]; }

	// Copies a column into a game table: table[row] = Id(column, row).
	void FillColumn(int column, DWORD* table) const;

	// Called by the dialog creation hooks: the template to use for dialog `dialogId`.
	static const BYTE* Replace(int dialogId, const BYTE* pTemplate);

private:
	bool Build(const BYTE* pTemplate);

	Spec Info {};
	std::vector<DWORD> OldIds;
	std::vector<DWORD> Ids;
	std::vector<BYTE> Template;
	bool Failed = false;
};
