/**
*  yrpp-spawner – player-count extension: in-game diplomacy dialog with one row per player.
*
*  Dialog resource 0x73 (DLGTEMPLATEEX, proc 0x657DA0, created by 0x6586D0 -> 0x622650).
*  Each row: flag icon, name, allies checkbox, chat checkbox, kills; rows are 20 units apart
*  from y=68, above "Taunts" at y=232. The proc takes control IDs from 8-entry tables:
*    0x8391FC name, 0x83921C kills, 0x83923C allies, 0x83925C chat (row 0 = own house: none)
*  and 0x4E3320 (row -> flag ID, a switch for rows 0..7). The chat checkboxes are stored per
*  row in SessionClass at 0xA8D108 (8 bytes; 0xA8D110/0xA8D111 follow).
*
*  RowDialog rebuilds the dialog with SPAWNER_MAX_PLAYERS rows; here:
*    - the four tables move to arrays of that size, and the two loops bounded by 8 follow;
*    - 0x4E3320 returns the new flag IDs for rows 8..;
*    - the chat bytes move to a bigger array; the three places that set them all to 1 (two
*      dword writes each) set the whole new array.
*/

#include "Spawner.DiplomacyDialog.h"
#include "Spawner.RowDialog.h"

#include <Utilities/Debug.h>
#include <Utilities/Macro.h>
#include <Utilities/PatchSet.h>

#include <cstring>

namespace
{
	constexpr int Rows = RowDialog::Rows;
	constexpr int OldRows = RowDialog::OldRows;
	constexpr DWORD None = RowDialog::NoId;

	enum Column { Flag, Name, Ally, Chat, Kills, Columns };

	constexpr DWORD OldIds[Columns * OldRows] = {
		0x6DA, 0x6DB, 0x6DC, 0x6DD, 0x6DE, 0x6DF, 0x6E0, 0x6E1, // flags   (0x4E3320)
		0x411, 0x412, 0x413, 0x414, 0x415, 0x416, 0x417, 0x418, // name    (table 0x8391FC)
		None,  0x6CF, 0x6D0, 0x6D1, 0x6D2, 0x6D3, 0x6D4, 0x6D5, // allies  (table 0x83923C)
		None,  0x6D6, 0x6D7, 0x6D8, 0x6D9, 0x6E2, 0x6E3, 0x6E4, // chat    (table 0x83925C)
		0x419, 0x41A, 0x41B, 0x41C, 0x41D, 0x41E, 0x41F, 0x420, // kills   (table 0x83921C)
	};

	RowDialog Dialog;
	DWORD NameIds[Rows], KillIds[Rows], AllyIds[Rows], ChatIds[Rows];

	// "Chat enabled" per row; whole DWORDs because the game resets it with dword writes.
	constexpr int ChatOnSize = ((Rows > OldRows ? Rows : OldRows) + 3) & ~3;
	alignas(4) BYTE ChatOn[ChatOnSize];

	bool Enabled = false;

	DWORD Addr(const void* p, DWORD offset = 0) { return reinterpret_cast<DWORD>(p) + offset; }

	void SetChatOnTail(DWORD value) // the game's second dword write -> rest of the array
	{
		for (int i = 4; i < ChatOnSize; i += 4)
			std::memcpy(ChatOn + i, &value, 4);
	}
}

bool DiplomacyDialog::Apply()
{
	constexpr DWORD end = Rows * 4;

	PatchSet patches("DiplomacyDialog");
	patches
		.ExpectTable(0x8391FC, &OldIds[Name * OldRows], OldRows)
		.ExpectTable(0x83921C, &OldIds[Kills * OldRows], OldRows)
		.ExpectTable(0x83923C, &OldIds[Ally * OldRows], OldRows)
		.ExpectTable(0x83925C, &OldIds[Chat * OldRows], OldRows)
		// ID tables
		.Dword(0x657DF5, 0x8391FC, Addr(NameIds))      // 00657DF3  mov eax, [ebx + 0x8391fc]    (clear texts)
		.Dword(0x657E14, 0x83921C, Addr(KillIds))      // 00657E12  mov eax, [ebx + 0x83921c]
		.Byte(0x657E30, 0x20, Rows * 4)                // 00657E2E  cmp ebx, 0x20
		.Dword(0x657E62, 0x839240, Addr(AllyIds, 4))   // 00657E60  mov eax, [ecx + 0x839240]    (rows 1..: checkboxes)
		.Dword(0x657E72, 0x839260, Addr(ChatIds, 4))   // 00657E70  mov eax, [edx + 0x839260]
		.Dword(0x65800A, 0x839200, Addr(NameIds, 4))   // 00658008  mov eax, [edx + 0x839200]
		.Dword(0x65804E, 0x839220, Addr(KillIds, 4))   // 0065804C  mov eax, [ecx + 0x839220]
		.Byte(0x658074, 0x1C, (Rows - 1) * 4)          // 00658072  cmp eax, 0x1c
		.Dword(0x6581E2, 0x83923C, Addr(AllyIds))      // 006581E1  mov ecx, 0x83923c            (WM_COMMAND: find row)
		.Dword(0x6581EF, 0x83925C, Addr(AllyIds, end)) // 006581ED  cmp ecx, 0x83925c
		.Dword(0x6581F6, 0x83925C, Addr(ChatIds))      // 006581F5  mov ecx, 0x83925c
		.Dword(0x658203, 0x83927C, Addr(ChatIds, end)) // 00658201  cmp ecx, 0x83927c
		.Dword(0x658221, 0x83923C, Addr(AllyIds))      // 00658220  mov ecx, 0x83923c
		.Dword(0x65822F, 0x83925C, Addr(AllyIds, end)) // 0065822D  cmp ecx, 0x83925c
		.Dword(0x658299, 0x83925C, Addr(ChatIds))      // 00658298  mov ecx, 0x83925c
		.Dword(0x6582AC, 0x83927C, Addr(ChatIds, end)) // 006582AA  cmp ecx, 0x83927c
		.Dword(0x658349, 0x83921C, Addr(KillIds))      // 00658346  mov ebp, [eax*4 + 0x83921c]  (fill row)
		.Dword(0x658352, 0x8391FC, Addr(NameIds))      // 0065834F  mov edi, [eax*4 + 0x8391fc]
		.Dword(0x658498, 0x83923C, Addr(AllyIds))      // 00658495  mov eax, [edi*4 + 0x83923c]
		.Dword(0x658532, 0x83925C, Addr(ChatIds))      // 0065852F  mov edi, [edi*4 + 0x83925c]
		.Dword(0x65855C, 0x83925C, Addr(ChatIds))      // 00658559  mov edi, [edi*4 + 0x83925c]
		// chat-enabled bytes
		.Dword(0x53647E, 0xA8D108, Addr(ChatOn))       // 0053647C  mov al, [ebx + 0xa8d108]
		.Dword(0x55EEB8, 0xA8D108, Addr(ChatOn))       // 0055EEB6  cmp byte ptr [esi + 0xa8d108], 0
		.Dword(0x55EF73, 0xA8D108, Addr(ChatOn))       // 0055EF71  mov dl, [ecx + 0xa8d108]
		.Dword(0x657FA5, 0xA8D108, Addr(ChatOn))       // 00657FA3  mov cl, [edx + 0xa8d108]
		.Dword(0x6582C5, 0xA8D108, Addr(ChatOn))       // 006582C3  mov [edx + 0xa8d108], bl
		.Dword(0x4FC23F, 0xA8D108, Addr(ChatOn))       // 004FC23E  mov [0xa8d108], eax   (+ hook 0x4FC243)
		.Dword(0x52CAC9, 0xA8D108, Addr(ChatOn))       // 0052CAC8  mov [0xa8d108], eax   (+ hook 0x52CACD)
		.Dword(0x686B0A, 0xA8D108, Addr(ChatOn));      // 00686B08  mov [0xa8d108], ecx   (+ hook 0x686B0E)

	std::memset(ChatOn, 1, sizeof(ChatOn));
	std::memcpy(ChatOn, reinterpret_cast<const void*>(0xA8D108), OldRows);

	if (!patches.Apply())
		return false;

	RowDialog::Spec spec { "DiplomacyDialog", 0x73, 232, 0x7B0, Columns, OldIds };
	Dialog.Init(spec);
	Dialog.FillColumn(Name, NameIds);
	Dialog.FillColumn(Kills, KillIds);
	Dialog.FillColumn(Ally, AllyIds);
	Dialog.FillColumn(Chat, ChatIds);

	Enabled = true;
	Debug::Log("[Spawner] DiplomacyDialog: %d rows, %d chat flags\n", Rows, ChatOnSize);
	return true;
}

// Row -> flag icon control ID; the original handles rows 0..7.
DEFINE_HOOK(0x4E3320, Diplomacy_FlagId_ExtraRows, 0x6)
{
	GET(int, row, ECX);

	if (Enabled && row >= OldRows && row < Rows)
	{
		R->EAX(Dialog.Id(Flag, row));
		return 0x4E332B; // ret
	}

	return 0;
}

// "Chat enabled" reset (all 1): second dword write of the old array.
DEFINE_HOOK(0x4FC243, ChatOn_Reset_A, 0x5) // mov [0xa8d10c], eax
{
	if (!Enabled)
		return 0;
	SetChatOnTail(R->EAX());
	return 0x4FC248;
}

DEFINE_HOOK(0x52CACD, ChatOn_Reset_B, 0x5) // mov [0xa8d10c], eax
{
	if (!Enabled)
		return 0;
	SetChatOnTail(R->EAX());
	return 0x52CAD2;
}

DEFINE_HOOK(0x686B0E, ChatOn_Reset_C, 0x6) // mov [0xa8d10c], ecx
{
	if (!Enabled)
		return 0;
	SetChatOnTail(R->ECX());
	return 0x686B14;
}
