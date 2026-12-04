/**
*  yrpp-spawner – player-count extension: end-of-game score arrays.
*
*  The engine keeps per-player score data in fixed 8-entry globals:
*    0xA8D1FC  score entries, 8 x 0x70 bytes; 0xA8D57C/0xA8D580(count)/0xA8D58C(object) follow
*    0xABF958  sorted entry pointers for the graphical score screen, 8 x 4; another global at 0xABF978
*    0x89DF80  sorted entry pointers for the score dialog, 8 x 4; another global at 0x89DFA0
*  With more than 8 players entry 8.. overwrites the count and the object after it -> crash at 0x5C9917.
*
*  Every instruction that addresses these arrays carries the address as a 32-bit field
*  (absolute, or base+index with a 32-bit displacement), so it is patched in place to the
*  same offset inside a larger array owned by this DLL. Each patch first checks the
*  original value, and nothing is patched if any check fails (unknown executable).
*
*  Table generated from gamemd-spawn.exe (CnCNet, SHA1 6314ca9a...) by scanning all of .text.
*/

#include "Spawner.ScoreArrays.h"
#include "Spawner.Config.h"
#include <Utilities/Debug.h>
#include <Utilities/Patch.h>

#include <windows.h>

namespace
{
	constexpr DWORD ScoreBase       = 0xA8D1FC;
	constexpr DWORD ScoreStride     = 0x70;
	constexpr DWORD ScoreInitOffset = 0x2C;     // init loop walks entry+0x2C
	constexpr DWORD SortListBase    = 0xABF958;
	constexpr DWORD DialogListBase  = 0x89DF80;

	alignas(16) BYTE  NewScore[ScoreStride * SPAWNER_MAX_PLAYERS];
	alignas(16) DWORD NewSortList[SPAWNER_MAX_PLAYERS];
	alignas(16) DWORD NewDialogList[SPAWNER_MAX_PLAYERS];

	enum class Region { Score, ScoreEnd, SortList, DialogList };

	struct Fixup
	{
		DWORD Address;   // address of the 32-bit field inside the instruction
		DWORD Original;  // value expected there
		Region Kind;
	};

	const Fixup Fixups[] = {
	{ 0x0046DAE6, 0x00A8D1FC, Region::Score }, // 0046DAE4  lea ebx, [esi + 0xa8d1fc]
	{ 0x0046DAEC, 0x00A8D228, Region::Score }, // 0046DAEA  mov dword ptr [esi + 0xa8d228], 0
	{ 0x0046DB01, 0x00A8D22C, Region::Score }, // 0046DAFF  mov dword ptr [esi + 0xa8d22c], eax
	{ 0x0046DB07, 0x00A8D23C, Region::Score }, // 0046DB05  mov dword ptr [esi + 0xa8d23c], eax
	{ 0x0046DB0D, 0x00A8D24C, Region::Score }, // 0046DB0B  mov dword ptr [esi + 0xa8d24c], eax
	{ 0x0046DB13, 0x00A8D25C, Region::Score }, // 0046DB11  mov dword ptr [esi + 0xa8d25c], eax
	{ 0x0046DB1F, 0x00A8D224, Region::Score }, // 0046DB1D  mov dword ptr [esi + 0xa8d224], ecx
	{ 0x0046DB2F, 0x00A8D228, Region::Score }, // 0046DB2D  mov ecx, dword ptr [esi + 0xa8d228]
	{ 0x0046DB36, 0x00A8D228, Region::Score }, // 0046DB34  mov dword ptr [esi + 0xa8d228], ecx
	{ 0x0046DB6C, 0x00A8D23C, Region::Score }, // 0046DB6A  mov dword ptr [esi + 0xa8d23c], eax
	{ 0x0046DB86, 0x00A8D22C, Region::Score }, // 0046DB84  mov dword ptr [esi + 0xa8d22c], edx
	{ 0x0046DBCA, 0x00A8D24C, Region::Score }, // 0046DBC8  mov dword ptr [esi + 0xa8d24c], eax
	{ 0x0046DBDA, 0x00A8D25C, Region::Score }, // 0046DBD8  add dword ptr [esi + 0xa8d25c], edi
	{ 0x0046DBE0, 0x00A8D228, Region::Score }, // 0046DBDE  mov eax, dword ptr [esi + 0xa8d228]
	{ 0x0046DBF4, 0x00A8D25C, Region::Score }, // 0046DBF2  mov ecx, dword ptr [esi + 0xa8d25c]
	{ 0x0046DBFA, 0x00A8D24C, Region::Score }, // 0046DBF8  mov edx, dword ptr [esi + 0xa8d24c]
	{ 0x0046DC01, 0x00A8D23C, Region::Score }, // 0046DBFF  mov ecx, dword ptr [esi + 0xa8d23c]
	{ 0x0046DC08, 0x00A8D22C, Region::Score }, // 0046DC06  mov edx, dword ptr [esi + 0xa8d22c]
	{ 0x0046DC0F, 0x00A8D224, Region::Score }, // 0046DC0D  mov ecx, dword ptr [esi + 0xa8d224]
	{ 0x0046DC5C, 0x0089DF80, Region::DialogList }, // 0046DC5B  mov ecx, 0x89df80
	{ 0x0046DC61, 0x00A8D1FC, Region::Score }, // 0046DC60  mov eax, 0xa8d1fc
	{ 0x0046DC80, 0x0089DF80, Region::DialogList }, // 0046DC7F  push 0x89df80
	{ 0x0046E77C, 0x0089DF80, Region::DialogList }, // 0046E77B  mov edi, 0x89df80
	{ 0x0046E83D, 0x0089DF80, Region::DialogList }, // 0046E839  mov dword ptr [esp + 0x10], 0x89df80
	{ 0x0046EF65, 0x0089DF80, Region::DialogList }, // 0046EF61  mov dword ptr [esp + 0x18], 0x89df80
	{ 0x0046FC8E, 0x0089DF80, Region::DialogList }, // 0046FC8D  mov eax, 0x89df80
	{ 0x0046FCB3, 0x0089DF80, Region::DialogList }, // 0046FCB2  mov ecx, 0x89df80
	{ 0x0046FCB8, 0x00A8D1FC, Region::Score }, // 0046FCB7  mov eax, 0xa8d1fc
	{ 0x0046FCD7, 0x0089DF80, Region::DialogList }, // 0046FCD6  push 0x89df80
	{ 0x004700BD, 0x0089DF80, Region::DialogList }, // 004700BC  mov ebp, 0x89df80
	{ 0x0047035A, 0x0089DF80, Region::DialogList }, // 00470359  mov ebp, 0x89df80
	{ 0x004705D8, 0x0089DF80, Region::DialogList }, // 004705D7  mov ebp, 0x89df80
	{ 0x0052CA95, 0x00A8D228, Region::Score }, // 0052CA94  mov ecx, 0xa8d228
	{ 0x0052CABD, 0x00A8D5A8, Region::ScoreEnd }, // 0052CABB  cmp ecx, 0xa8d5a8
	{ 0x0052DAE7, 0x00A8D23C, Region::Score }, // 0052DAE4  mov dword ptr [edx*4 + 0xa8d23c], ebp
	{ 0x005C3AF5, 0x00A8D23C, Region::Score }, // 005C3AF2  mov dword ptr [edx*4 + 0xa8d23c], ecx
	{ 0x005C970B, 0x00ABF958, Region::SortList }, // 005C970A  mov edi, 0xabf958
	{ 0x005C9913, 0x00A8D1FC, Region::Score }, // 005C9911  lea ebx, [esi + 0xa8d1fc]
	{ 0x005C9919, 0x00A8D228, Region::Score }, // 005C9917  mov dword ptr [esi + 0xa8d228], 0
	{ 0x005C992E, 0x00A8D22C, Region::Score }, // 005C992C  mov dword ptr [esi + 0xa8d22c], eax
	{ 0x005C9934, 0x00A8D23C, Region::Score }, // 005C9932  mov dword ptr [esi + 0xa8d23c], eax
	{ 0x005C993A, 0x00A8D24C, Region::Score }, // 005C9938  mov dword ptr [esi + 0xa8d24c], eax
	{ 0x005C9940, 0x00A8D25C, Region::Score }, // 005C993E  mov dword ptr [esi + 0xa8d25c], eax
	{ 0x005C994C, 0x00A8D224, Region::Score }, // 005C994A  mov dword ptr [esi + 0xa8d224], ecx
	{ 0x005C995C, 0x00A8D228, Region::Score }, // 005C995A  mov ecx, dword ptr [esi + 0xa8d228]
	{ 0x005C9963, 0x00A8D228, Region::Score }, // 005C9961  mov dword ptr [esi + 0xa8d228], ecx
	{ 0x005C9999, 0x00A8D23C, Region::Score }, // 005C9997  mov dword ptr [esi + 0xa8d23c], eax
	{ 0x005C99B3, 0x00A8D22C, Region::Score }, // 005C99B1  mov dword ptr [esi + 0xa8d22c], edx
	{ 0x005C99E7, 0x00A8D24C, Region::Score }, // 005C99E5  mov dword ptr [esi + 0xa8d24c], eax
	{ 0x005C99F7, 0x00A8D25C, Region::Score }, // 005C99F5  add dword ptr [esi + 0xa8d25c], eax
	{ 0x005C9A07, 0x00A8D25C, Region::Score }, // 005C9A05  mov edi, dword ptr [esi + 0xa8d25c]
	{ 0x005C9A2C, 0x00A8D25C, Region::Score }, // 005C9A2A  mov dword ptr [esi + 0xa8d25c], eax
	{ 0x005C9A32, 0x00A8D228, Region::Score }, // 005C9A30  mov eax, dword ptr [esi + 0xa8d228]
	{ 0x005C9A46, 0x00A8D25C, Region::Score }, // 005C9A44  mov ecx, dword ptr [esi + 0xa8d25c]
	{ 0x005C9A4C, 0x00A8D24C, Region::Score }, // 005C9A4A  mov edx, dword ptr [esi + 0xa8d24c]
	{ 0x005C9A53, 0x00A8D23C, Region::Score }, // 005C9A51  mov ecx, dword ptr [esi + 0xa8d23c]
	{ 0x005C9A5A, 0x00A8D22C, Region::Score }, // 005C9A58  mov edx, dword ptr [esi + 0xa8d22c]
	{ 0x005C9A61, 0x00A8D224, Region::Score }, // 005C9A5F  mov ecx, dword ptr [esi + 0xa8d224]
	{ 0x005C9AAC, 0x00ABF958, Region::SortList }, // 005C9AAB  mov ecx, 0xabf958
	{ 0x005C9AB1, 0x00A8D1FC, Region::Score }, // 005C9AB0  mov eax, 0xa8d1fc
	{ 0x005C9AD0, 0x00ABF958, Region::SortList }, // 005C9ACF  push 0xabf958
	{ 0x005C9D52, 0x00ABF958, Region::SortList }, // 005C9D51  mov ecx, 0xabf958
	{ 0x005C9D57, 0x00A8D1FC, Region::Score }, // 005C9D56  mov eax, 0xa8d1fc
	{ 0x005C9D76, 0x00ABF958, Region::SortList }, // 005C9D75  push 0xabf958
	{ 0x005C9DF7, 0x00ABF958, Region::SortList }, // 005C9DF4  mov edx, dword ptr [ecx*4 + 0xabf958]
	{ 0x005C9E8D, 0x00ABF958, Region::SortList }, // 005C9E8A  mov ecx, dword ptr [edx*4 + 0xabf958]
	{ 0x005C9ECC, 0x00ABF958, Region::SortList }, // 005C9EC9  mov ecx, dword ptr [eax*4 + 0xabf958]
	{ 0x005C9F28, 0x00ABF958, Region::SortList }, // 005C9F25  mov ecx, dword ptr [eax*4 + 0xabf958]
	{ 0x005C9F84, 0x00ABF958, Region::SortList }, // 005C9F81  mov ecx, dword ptr [eax*4 + 0xabf958]
	{ 0x005C9FE0, 0x00ABF958, Region::SortList }, // 005C9FDD  mov ecx, dword ptr [eax*4 + 0xabf958]
	{ 0x007877CF, 0x00A8D1FC, Region::Score }, // 007877CD  add ecx, 0xa8d1fc
	};

	DWORD Relocate(const Fixup& f)
	{
		switch (f.Kind)
		{
		case Region::Score:
			return reinterpret_cast<DWORD>(NewScore) + (f.Original - ScoreBase);
		case Region::ScoreEnd:
			return reinterpret_cast<DWORD>(NewScore) + ScoreInitOffset + ScoreStride * SPAWNER_MAX_PLAYERS;
		case Region::SortList:
			return reinterpret_cast<DWORD>(NewSortList) + (f.Original - SortListBase);
		case Region::DialogList:
			return reinterpret_cast<DWORD>(NewDialogList) + (f.Original - DialogListBase);
		}
		return f.Original;
	}
}

bool ScoreArrays::Apply()
{
	for (const auto& f : Fixups)
	{
		if (*reinterpret_cast<const DWORD*>(f.Address) != f.Original)
		{
			Debug::Log("[Spawner] ScoreArrays: unexpected value at 0x%08X (expected 0x%08X) - not patching\n", f.Address, f.Original);
			return false;
		}
	}

	// Loop counts that are literally 8.
	const bool countsOk =
		*reinterpret_cast<const DWORD*>(0x5C9706) == 8 &&   // 005C9705 mov ecx, 8 ; rep stosd clears the sort list
		*reinterpret_cast<const BYTE*>(0x7877BA) == 8;      // 007877B8 cmp eax, 8 ; local player's score index
	if (!countsOk)
	{
		Debug::Log("[Spawner] ScoreArrays: unexpected loop counts - not patching\n");
		return false;
	}

	for (const auto& f : Fixups)
		Patch::Apply_TYPED<DWORD>(f.Address, { Relocate(f) });

	Patch::Apply_TYPED<DWORD>(0x5C9706, { (DWORD)SPAWNER_MAX_PLAYERS });
	Patch::Apply_TYPED<BYTE>(0x7877BA, { (BYTE)SPAWNER_MAX_PLAYERS });

	Debug::Log("[Spawner] ScoreArrays: %u fixups applied, score arrays now hold %d players\n",
		(unsigned)std::size(Fixups), SPAWNER_MAX_PLAYERS);
	return true;
}
