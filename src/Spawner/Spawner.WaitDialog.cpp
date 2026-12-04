/**
*  yrpp-spawner – player-count extension: "waiting for players" dialog with one row per player.
*
*  Dialog resource 0xEA (DLGTEMPLATE, proc 0x64AE50), 8 rows from y=49, 20 units apart, above
*  the "Time allowed" text at y=219. Per row: a name button (IDs in the table at 0x837300) and a
*  hidden placeholder whose rectangle the progress bar is drawn into (IDs at 0x837320).
*
*  RowDialog rebuilds the dialog with SPAWNER_MAX_PLAYERS rows; here both ID tables move to
*  arrays of that size (init loop 0x64B0FF.., fill loop 0x64B12D..0x64B18F, bar drawing
*  0x64A7CE, which already runs once per player).
*/

#include "Spawner.WaitDialog.h"
#include "Spawner.RowDialog.h"

#include <Utilities/Debug.h>
#include <Utilities/PatchSet.h>

namespace
{
	constexpr int Rows = RowDialog::Rows;
	constexpr int OldRows = RowDialog::OldRows;

	enum Column { Name, Bar, Columns };

	constexpr DWORD OldIds[Columns * OldRows] = {
		0x640, 0x642, 0x641, 0x643, 0x644, 0x645, 0x646, 0x647, // name buttons (table 0x837300)
		0x648, 0x649, 0x64A, 0x64B, 0x64C, 0x64D, 0x64E, 0x64F, // progress bars (table 0x837320)
	};

	RowDialog Dialog;
	DWORD NameIds[Rows];
	DWORD BarIds[Rows];
}

bool WaitDialog::Apply()
{
	const auto names = reinterpret_cast<DWORD>(NameIds);
	const auto bars = reinterpret_cast<DWORD>(BarIds);

	PatchSet patches("WaitDialog");
	patches
		.ExpectTable(0x837300, &OldIds[Name * OldRows], OldRows)
		.ExpectTable(0x837320, &OldIds[Bar * OldRows], OldRows)
		.Dword(0x64B101, 0x837300, names) // 0064B0FF  mov edx, [esi + 0x837300]   (init loop, byte index)
		.Dword(0x64B110, 0x837320, bars)  // 0064B10E  mov eax, [esi + 0x837320]
		.Byte(0x64B122, 0x20, Rows * 4)   // 0064B120  cmp esi, 0x20
		.Dword(0x64B130, 0x837300, names) // 0064B12D  mov ecx, [esi*4 + 0x837300] (fill loop)
		.Dword(0x64B13B, 0x837320, bars)  // 0064B138  mov edx, [esi*4 + 0x837320]
		.Byte(0x64B191, 0x08, Rows)       // 0064B18F  cmp esi, 8
		.Dword(0x64A7D1, 0x837320, bars); // 0064A7CE  mov eax, [ebx*4 + 0x837320] (bar drawing)

	if (!patches.Apply())
		return false;

	// The game reads the tables only once the dialog exists, so they can be filled now.
	RowDialog::Spec spec { "WaitDialog", 0xEA, 219, 0x6A0, Columns, OldIds };
	Dialog.Init(spec);
	Dialog.FillColumn(Name, NameIds);
	Dialog.FillColumn(Bar, BarIds);

	Debug::Log("[Spawner] WaitDialog: %d rows\n", Rows);
	return true;
}
