/**
*  yrpp-spawner – player-count extension: network connection list.
*
*  IPXManagerClass (global at 0xA8E9C0, 0xAC bytes) keeps one connection per remote
*  player in IPXConnClass* Connection[7] at this+0x28 (NumConnections at this+0x44),
*  so at most 8 humans can be connected. The array cannot grow in place.
*
*  Fix: the whole object moves into a DLL buffer with 0x30 spare bytes in front of it,
*  and the connection array moves to this-0x30 (SPAWNER_MAX_PLAYERS - 1 = 11 entries, -0x30..-0x08):
*    - every 32-bit absolute reference to the object (0xA8E9C0..0xA8EA6B) is rewritten
*      to the same offset in the new object (363 sites, all in .text);
*    - every this-relative array access in the manager's methods has its 8-bit
*      displacement changed from +0x28 to -0x30 (43 sites; same instruction length);
*    - the two literal 7s (constructor clear count, Create_Connection limit) become 11.
*  All original bytes are checked first; if anything differs nothing is patched.
*
*  Tables generated from gamemd-spawn.exe (CnCNet) by scratchpad genipx.py.
*/

#include "Spawner.Connections.h"
#include "Spawner.Config.h"
#include <Utilities/Debug.h>
#include <Utilities/Patch.h>

#include <windows.h>
#include <cstring>
#include <iterator>

namespace
{
	constexpr DWORD OldBase     = 0xA8E9C0;
	constexpr DWORD ObjectSize  = 0xAC;
	constexpr DWORD OldArrayOff = 0x28;  // Connection[7]
	constexpr int   OldCount    = 7;
	constexpr BYTE  NewArrayDisp = 0xD0; // -0x30
	constexpr DWORD FrontSpace  = 0x30;
	constexpr int   NewCount    = SPAWNER_MAX_PLAYERS - 1;

	static_assert(NewCount * 4 <= FrontSpace, "connection array does not fit in front of the object");

	alignas(16) BYTE Block[FrontSpace + ObjectSize];
	IPXManagerClass* Current = reinterpret_cast<IPXManagerClass*>(OldBase);

	struct AbsFixup { DWORD Address; DWORD Original; };
	struct DispFixup { DWORD Address; };

	const AbsFixup AbsFixups[] = {
	{ 0x00430E3D, 0x00A8E9C0 }, // 00430E3C  mov ecx, 0xa8e9c0
	{ 0x004313E5, 0x00A8E9C0 }, // 004313E4  mov ecx, 0xa8e9c0
	{ 0x0043162E, 0x00A8E9C0 }, // 0043162D  mov ecx, 0xa8e9c0
	{ 0x0046D624, 0x00A8E9C0 }, // 0046D623  mov ecx, 0xa8e9c0
	{ 0x0046D62E, 0x00A8E9C0 }, // 0046D62D  mov ecx, 0xa8e9c0
	{ 0x0046D891, 0x00A8E9C0 }, // 0046D890  mov ecx, 0xa8e9c0
	{ 0x0046D89B, 0x00A8E9C0 }, // 0046D89A  mov ecx, 0xa8e9c0
	{ 0x0046E265, 0x00A8E9C0 }, // 0046E264  mov ecx, 0xa8e9c0
	{ 0x0046E26F, 0x00A8E9C0 }, // 0046E26E  mov ecx, 0xa8e9c0
	{ 0x0046E314, 0x00A8E9C0 }, // 0046E313  mov ecx, 0xa8e9c0
	{ 0x0046E324, 0x00A8E9C0 }, // 0046E323  mov ecx, 0xa8e9c0
	{ 0x0046E3DA, 0x00A8E9C0 }, // 0046E3D9  mov ecx, 0xa8e9c0
	{ 0x0046E3E4, 0x00A8E9C0 }, // 0046E3E3  mov ecx, 0xa8e9c0
	{ 0x0046E556, 0x00A8E9C0 }, // 0046E555  mov ecx, 0xa8e9c0
	{ 0x0046E560, 0x00A8E9C0 }, // 0046E55F  mov ecx, 0xa8e9c0
	{ 0x0046E695, 0x00A8E9C0 }, // 0046E694  mov ecx, 0xa8e9c0
	{ 0x0046E69F, 0x00A8E9C0 }, // 0046E69E  mov ecx, 0xa8e9c0
	{ 0x0046EB2F, 0x00A8E9C0 }, // 0046EB2E  mov ecx, 0xa8e9c0
	{ 0x0046EB3F, 0x00A8E9C0 }, // 0046EB3E  mov ecx, 0xa8e9c0
	{ 0x0046ED3B, 0x00A8E9C0 }, // 0046ED3A  mov ecx, 0xa8e9c0
	{ 0x0046ED45, 0x00A8E9C0 }, // 0046ED44  mov ecx, 0xa8e9c0
	{ 0x0046FD07, 0x00A8E9C0 }, // 0046FD06  mov ecx, 0xa8e9c0
	{ 0x0046FE1D, 0x00A8E9C0 }, // 0046FE1C  mov ecx, 0xa8e9c0
	{ 0x0046FE2C, 0x00A8E9C0 }, // 0046FE2B  mov ecx, 0xa8e9c0
	{ 0x0046FF2A, 0x00A8E9C0 }, // 0046FF29  mov ecx, 0xa8e9c0
	{ 0x0046FF39, 0x00A8E9C0 }, // 0046FF38  mov ecx, 0xa8e9c0
	{ 0x0046FFF0, 0x00A8E9C0 }, // 0046FFEF  mov ecx, 0xa8e9c0
	{ 0x0046FFFF, 0x00A8E9C0 }, // 0046FFFE  mov ecx, 0xa8e9c0
	{ 0x0047004A, 0x00A8E9C0 }, // 00470049  mov ecx, 0xa8e9c0
	{ 0x00470068, 0x00A8E9C0 }, // 00470067  mov ecx, 0xa8e9c0
	{ 0x00470298, 0x00A8E9C0 }, // 00470297  mov ecx, 0xa8e9c0
	{ 0x004702A7, 0x00A8E9C0 }, // 004702A6  mov ecx, 0xa8e9c0
	{ 0x004708E5, 0x00A8E9C0 }, // 004708E4  mov ecx, 0xa8e9c0
	{ 0x004708F4, 0x00A8E9C0 }, // 004708F3  mov ecx, 0xa8e9c0
	{ 0x00470ADC, 0x00A8E9C0 }, // 00470ADB  mov ecx, 0xa8e9c0
	{ 0x00470AEB, 0x00A8E9C0 }, // 00470AEA  mov ecx, 0xa8e9c0
	{ 0x00470B77, 0x00A8E9C0 }, // 00470B76  mov ecx, 0xa8e9c0
	{ 0x00470B86, 0x00A8E9C0 }, // 00470B85  mov ecx, 0xa8e9c0
	{ 0x00470BC5, 0x00A8E9C0 }, // 00470BC4  mov ecx, 0xa8e9c0
	{ 0x0048C2CC, 0x00A8EA0C }, // 0048C2CB  mov eax, dword ptr [0xa8ea0c]
	{ 0x0048C4BF, 0x00A8EA0C }, // 0048C4BD  mov edx, dword ptr [0xa8ea0c]
	{ 0x0048D236, 0x00A8E9C0 }, // 0048D235  mov ecx, 0xa8e9c0
	{ 0x0048D2A8, 0x00A8E9C0 }, // 0048D2A7  mov ecx, 0xa8e9c0
	{ 0x0048D2B2, 0x00A8E9C0 }, // 0048D2B1  mov ecx, 0xa8e9c0
	{ 0x0048D352, 0x00A8E9C0 }, // 0048D351  mov ecx, 0xa8e9c0
	{ 0x0048D371, 0x00A8E9C0 }, // 0048D370  mov ecx, 0xa8e9c0
	{ 0x0048D468, 0x00A8E9C0 }, // 0048D467  mov ecx, 0xa8e9c0
	{ 0x0048D499, 0x00A8E9C0 }, // 0048D498  mov ecx, 0xa8e9c0
	{ 0x0048D4DC, 0x00A8E9C0 }, // 0048D4DB  mov ecx, 0xa8e9c0
	{ 0x0048D4E6, 0x00A8E9C0 }, // 0048D4E5  mov ecx, 0xa8e9c0
	{ 0x0048D50C, 0x00A8E9C0 }, // 0048D50B  mov ecx, 0xa8e9c0
	{ 0x0048D549, 0x00A8E9C0 }, // 0048D548  mov ecx, 0xa8e9c0
	{ 0x0048D5B8, 0x00A8E9C0 }, // 0048D5B7  mov ecx, 0xa8e9c0
	{ 0x0048D5CD, 0x00A8E9C0 }, // 0048D5CC  mov ecx, 0xa8e9c0
	{ 0x0048D5E1, 0x00A8E9C0 }, // 0048D5E0  mov ecx, 0xa8e9c0
	{ 0x0048D5F6, 0x00A8E9C0 }, // 0048D5F5  mov ecx, 0xa8e9c0
	{ 0x0048D81B, 0x00A8E9C0 }, // 0048D81A  mov ecx, 0xa8e9c0
	{ 0x0048D830, 0x00A8E9C0 }, // 0048D82F  mov ecx, 0xa8e9c0
	{ 0x0048D83C, 0x00A8E9C0 }, // 0048D83B  mov ecx, 0xa8e9c0
	{ 0x0048D85F, 0x00A8E9C0 }, // 0048D85E  mov ecx, 0xa8e9c0
	{ 0x0048DAD9, 0x00A8E9C0 }, // 0048DAD8  mov ecx, 0xa8e9c0
	{ 0x0048DAE3, 0x00A8E9C0 }, // 0048DAE2  mov ecx, 0xa8e9c0
	{ 0x004C7C75, 0x00A8E9C0 }, // 004C7C74  mov ecx, 0xa8e9c0
	{ 0x004C7E9C, 0x00A8E9C0 }, // 004C7E9B  mov ecx, 0xa8e9c0
	{ 0x004E80BC, 0x00A8E9C0 }, // 004E80BB  mov ecx, 0xa8e9c0
	{ 0x004E80E1, 0x00A8E9C0 }, // 004E80E0  mov ecx, 0xa8e9c0
	{ 0x0052DC55, 0x00A8EA0C }, // 0052DC53  cmp dword ptr [0xa8ea0c], ebx
	{ 0x0052E9E5, 0x00A8E9C0 }, // 0052E9E4  mov ecx, 0xa8e9c0
	{ 0x0052E9FE, 0x00A8E9C0 }, // 0052E9FD  mov ecx, 0xa8e9c0
	{ 0x0052EA14, 0x00A8E9C0 }, // 0052EA13  mov ecx, 0xa8e9c0
	{ 0x0052EA1E, 0x00A8E9C0 }, // 0052EA1D  mov ecx, 0xa8e9c0
	{ 0x0052EA37, 0x00A8E9C0 }, // 0052EA36  mov ecx, 0xa8e9c0
	{ 0x0052EA4B, 0x00A8E9C0 }, // 0052EA4A  mov ecx, 0xa8e9c0
	{ 0x0052EA64, 0x00A8E9C0 }, // 0052EA63  mov ecx, 0xa8e9c0
	{ 0x0052EA7D, 0x00A8E9C0 }, // 0052EA7C  mov ecx, 0xa8e9c0
	{ 0x0052EA93, 0x00A8E9C0 }, // 0052EA92  mov ecx, 0xa8e9c0
	{ 0x0052F47B, 0x00A8E9C0 }, // 0052F47A  mov ecx, 0xa8e9c0
	{ 0x0052F8C6, 0x00A8E9C0 }, // 0052F8C5  mov ecx, 0xa8e9c0
	{ 0x0053648B, 0x00A8E9C0 }, // 0053648A  mov ecx, 0xa8e9c0
	{ 0x005364A8, 0x00A8E9C0 }, // 005364A7  mov ecx, 0xa8e9c0
	{ 0x005364B4, 0x00A8E9C0 }, // 005364B3  mov ecx, 0xa8e9c0
	{ 0x005364CE, 0x00A8E9C0 }, // 005364CD  mov ecx, 0xa8e9c0
	{ 0x00536504, 0x00A8E9C0 }, // 00536503  mov ecx, 0xa8e9c0
	{ 0x0053650E, 0x00A8E9C0 }, // 0053650D  mov ecx, 0xa8e9c0
	{ 0x00536556, 0x00A8E9C0 }, // 00536555  mov ecx, 0xa8e9c0
	{ 0x0053656C, 0x00A8E9C0 }, // 0053656B  mov ecx, 0xa8e9c0
	{ 0x0053F78E, 0x00A8E9C0 }, // 0053F78D  mov ecx, 0xa8e9c0
	{ 0x0053F7C0, 0x00A8E9C0 }, // 0053F7BF  mov ecx, 0xa8e9c0
	{ 0x0053F7CF, 0x00A8E9C0 }, // 0053F7CE  mov ecx, 0xa8e9c0
	{ 0x0053FEC4, 0x00A8EA0C }, // 0053FEC3  mov eax, dword ptr [0xa8ea0c]
	{ 0x0054288A, 0x00A8EA10 }, // 00542889  mov eax, dword ptr [0xa8ea10]
	{ 0x0055CF45, 0x00A8EA0C }, // 0055CF44  mov eax, dword ptr [0xa8ea0c]
	{ 0x0055D2C9, 0x00A8EA0C }, // 0055D2C7  cmp dword ptr [0xa8ea0c], ebx
	{ 0x0055D5BD, 0x00A8E9C0 }, // 0055D5BC  mov ecx, 0xa8e9c0
	{ 0x0055D5DE, 0x00A8E9C0 }, // 0055D5DD  mov ecx, 0xa8e9c0
	{ 0x0055D8DF, 0x00A8E9C0 }, // 0055D8DE  mov ecx, 0xa8e9c0
	{ 0x0055EFB0, 0x00A8E9C0 }, // 0055EFAF  mov ecx, 0xa8e9c0
	{ 0x0055EFC9, 0x00A8E9C0 }, // 0055EFC8  mov ecx, 0xa8e9c0
	{ 0x0055EFD5, 0x00A8E9C0 }, // 0055EFD4  mov ecx, 0xa8e9c0
	{ 0x0055EFEF, 0x00A8E9C0 }, // 0055EFEE  mov ecx, 0xa8e9c0
	{ 0x0055F027, 0x00A8E9C0 }, // 0055F026  mov ecx, 0xa8e9c0
	{ 0x0055F031, 0x00A8E9C0 }, // 0055F030  mov ecx, 0xa8e9c0
	{ 0x0055F081, 0x00A8E9C0 }, // 0055F080  mov ecx, 0xa8e9c0
	{ 0x0055F09F, 0x00A8E9C0 }, // 0055F09E  mov ecx, 0xa8e9c0
	{ 0x0055F3F6, 0x00A8E9C0 }, // 0055F3F5  mov ecx, 0xa8e9c0
	// 0055F667 mov ecx, 0xa8e9c0: hooked by MPDebugPrint_DrawEventQueueDelay, which sets ECX itself.
	{ 0x005C4B07, 0x00A8E9C0 }, // 005C4B06  mov ecx, 0xa8e9c0
	{ 0x005C4B1C, 0x00A8E9C0 }, // 005C4B1B  mov ecx, 0xa8e9c0
	{ 0x005C4BFD, 0x00A8E9C0 }, // 005C4BFC  mov ecx, 0xa8e9c0
	{ 0x005C4C0C, 0x00A8E9C0 }, // 005C4C0B  mov ecx, 0xa8e9c0
	{ 0x005C4C17, 0x00A8E9C0 }, // 005C4C16  mov ecx, 0xa8e9c0
	{ 0x005C4C21, 0x00A8E9C0 }, // 005C4C20  mov ecx, 0xa8e9c0
	{ 0x005C4C38, 0x00A8EA0C }, // 005C4C36  cmp dword ptr [0xa8ea0c], ebx
	{ 0x005D9132, 0x00A8E9C0 }, // 005D9131  mov ecx, 0xa8e9c0
	{ 0x005D9188, 0x00A8E9C0 }, // 005D9187  mov ecx, 0xa8e9c0
	{ 0x005D91A7, 0x00A8E9C0 }, // 005D91A6  mov ecx, 0xa8e9c0
	{ 0x005D91E6, 0x00A8E9C0 }, // 005D91E5  mov ecx, 0xa8e9c0
	{ 0x005D929E, 0x00A8E9C0 }, // 005D929D  mov ecx, 0xa8e9c0
	{ 0x005D92AD, 0x00A8E9C0 }, // 005D92AC  mov ecx, 0xa8e9c0
	{ 0x005D92D7, 0x00A8E9C0 }, // 005D92D6  mov ecx, 0xa8e9c0
	{ 0x005D932B, 0x00A8E9C0 }, // 005D932A  mov ecx, 0xa8e9c0
	{ 0x005DA6C4, 0x00A8E9C0 }, // 005DA6C3  mov ecx, 0xa8e9c0
	{ 0x005DA702, 0x00A8E9C0 }, // 005DA701  mov ecx, 0xa8e9c0
	{ 0x005DA859, 0x00A8E9C0 }, // 005DA858  mov ecx, 0xa8e9c0
	{ 0x005DAA36, 0x00A8E9C0 }, // 005DAA35  mov ecx, 0xa8e9c0
	{ 0x005DAFA0, 0x00A8E9C0 }, // 005DAF9F  mov ecx, 0xa8e9c0
	{ 0x005DB629, 0x00A8E9C0 }, // 005DB628  mov ecx, 0xa8e9c0
	{ 0x005DB684, 0x00A8E9C0 }, // 005DB683  mov ecx, 0xa8e9c0
	{ 0x005DB6C2, 0x00A8E9C0 }, // 005DB6C1  mov ecx, 0xa8e9c0
	{ 0x005DB979, 0x00A8E9C0 }, // 005DB978  mov ecx, 0xa8e9c0
	{ 0x005DC388, 0x00A8E9C0 }, // 005DC387  mov ecx, 0xa8e9c0
	{ 0x005DC428, 0x00A8E9C0 }, // 005DC427  mov ecx, 0xa8e9c0
	{ 0x005DC43E, 0x00A8E9C0 }, // 005DC43D  mov ecx, 0xa8e9c0
	{ 0x005DC6F4, 0x00A8E9C0 }, // 005DC6F3  mov ecx, 0xa8e9c0
	{ 0x005DC72A, 0x00A8E9C0 }, // 005DC729  mov ecx, 0xa8e9c0
	{ 0x005DC751, 0x00A8E9C0 }, // 005DC750  mov ecx, 0xa8e9c0
	{ 0x005DC764, 0x00A8E9C0 }, // 005DC763  mov ecx, 0xa8e9c0
	{ 0x005DC781, 0x00A8E9C0 }, // 005DC780  mov ecx, 0xa8e9c0
	{ 0x005DC7B7, 0x00A8E9C0 }, // 005DC7B6  mov ecx, 0xa8e9c0
	{ 0x005DC861, 0x00A8E9C0 }, // 005DC860  mov ecx, 0xa8e9c0
	{ 0x005DC894, 0x00A8E9C0 }, // 005DC893  mov ecx, 0xa8e9c0
	{ 0x005DC8B8, 0x00A8E9C0 }, // 005DC8B7  mov ecx, 0xa8e9c0
	{ 0x005DC8CB, 0x00A8E9C0 }, // 005DC8CA  mov ecx, 0xa8e9c0
	{ 0x005DC8E8, 0x00A8E9C0 }, // 005DC8E7  mov ecx, 0xa8e9c0
	{ 0x005DC91E, 0x00A8E9C0 }, // 005DC91D  mov ecx, 0xa8e9c0
	{ 0x005DD252, 0x00A8E9C0 }, // 005DD251  mov ecx, 0xa8e9c0
	{ 0x005DD28D, 0x00A8E9C0 }, // 005DD28C  mov ecx, 0xa8e9c0
	{ 0x005DD2F9, 0x00A8E9C0 }, // 005DD2F8  mov ecx, 0xa8e9c0
	{ 0x005DD31E, 0x00A8E9C0 }, // 005DD31D  mov ecx, 0xa8e9c0
	{ 0x005DD346, 0x00A8E9C0 }, // 005DD345  mov ecx, 0xa8e9c0
	{ 0x005DD35D, 0x00A8E9C0 }, // 005DD35C  mov ecx, 0xa8e9c0
	{ 0x005DD43E, 0x00A8E9C0 }, // 005DD43D  mov ecx, 0xa8e9c0
	{ 0x005DD4B9, 0x00A8E9C0 }, // 005DD4B8  mov ecx, 0xa8e9c0
	{ 0x005DD4DE, 0x00A8E9C0 }, // 005DD4DD  mov ecx, 0xa8e9c0
	{ 0x005DD50B, 0x00A8E9C0 }, // 005DD50A  mov ecx, 0xa8e9c0
	{ 0x005DD522, 0x00A8E9C0 }, // 005DD521  mov ecx, 0xa8e9c0
	{ 0x005DD542, 0x00A8E9C0 }, // 005DD541  mov ecx, 0xa8e9c0
	{ 0x005DD55A, 0x00A8E9C0 }, // 005DD559  mov ecx, 0xa8e9c0
	{ 0x005DD572, 0x00A8E9C0 }, // 005DD571  mov ecx, 0xa8e9c0
	{ 0x005DD5C6, 0x00A8E9C0 }, // 005DD5C5  mov ecx, 0xa8e9c0
	{ 0x005DD5EF, 0x00A8E9C0 }, // 005DD5EE  mov ecx, 0xa8e9c0
	{ 0x005DD631, 0x00A8E9C0 }, // 005DD630  mov ecx, 0xa8e9c0
	{ 0x005DD696, 0x00A8E9C0 }, // 005DD695  mov ecx, 0xa8e9c0
	{ 0x005DD81A, 0x00A8E9C0 }, // 005DD819  mov ecx, 0xa8e9c0
	{ 0x005DD833, 0x00A8E9C0 }, // 005DD832  mov ecx, 0xa8e9c0
	{ 0x005DD842, 0x00A8E9C0 }, // 005DD841  mov ecx, 0xa8e9c0
	{ 0x005DD854, 0x00A8E9C0 }, // 005DD853  mov ecx, 0xa8e9c0
	{ 0x005DD86E, 0x00A8E9C0 }, // 005DD86D  mov ecx, 0xa8e9c0
	{ 0x005DD8A7, 0x00A8E9C0 }, // 005DD8A6  mov ecx, 0xa8e9c0
	{ 0x005DD8B9, 0x00A8E9C0 }, // 005DD8B8  mov ecx, 0xa8e9c0
	{ 0x005DD8D9, 0x00A8E9C0 }, // 005DD8D8  mov ecx, 0xa8e9c0
	{ 0x005DD93E, 0x00A8E9C0 }, // 005DD93D  mov ecx, 0xa8e9c0
	{ 0x005DD951, 0x00A8E9C0 }, // 005DD950  mov ecx, 0xa8e9c0
	{ 0x005DD95F, 0x00A8E9C0 }, // 005DD95E  mov ecx, 0xa8e9c0
	{ 0x005DD972, 0x00A8E9C0 }, // 005DD971  mov ecx, 0xa8e9c0
	{ 0x005DD9AD, 0x00A8E9C0 }, // 005DD9AC  mov ecx, 0xa8e9c0
	{ 0x005DD9E6, 0x00A8E9C0 }, // 005DD9E5  mov ecx, 0xa8e9c0
	{ 0x005DD9F0, 0x00A8E9C0 }, // 005DD9EF  mov ecx, 0xa8e9c0
	{ 0x005DDB22, 0x00A8E9C0 }, // 005DDB21  mov ecx, 0xa8e9c0
	{ 0x005DDB59, 0x00A8E9C0 }, // 005DDB58  mov ecx, 0xa8e9c0
	{ 0x005DDB81, 0x00A8E9C0 }, // 005DDB80  mov ecx, 0xa8e9c0
	{ 0x005DDB8B, 0x00A8E9C0 }, // 005DDB8A  mov ecx, 0xa8e9c0
	{ 0x005DDB99, 0x00A8E9C0 }, // 005DDB98  mov ecx, 0xa8e9c0
	{ 0x005DDBAC, 0x00A8E9C0 }, // 005DDBAB  mov ecx, 0xa8e9c0
	{ 0x005DE4A3, 0x00A8E9C0 }, // 005DE4A2  mov ecx, 0xa8e9c0
	{ 0x005DE4F3, 0x00A8E9C0 }, // 005DE4F2  mov ecx, 0xa8e9c0
	{ 0x005DEB39, 0x00A8E9C0 }, // 005DEB38  mov ecx, 0xa8e9c0
	{ 0x005DF7DF, 0x00A8E9C0 }, // 005DF7DE  mov ecx, 0xa8e9c0
	{ 0x005DF929, 0x00A8E9C0 }, // 005DF928  mov ecx, 0xa8e9c0
	{ 0x005DF98D, 0x00A8E9C0 }, // 005DF98C  mov ecx, 0xa8e9c0
	{ 0x005DF9A9, 0x00A8E9C0 }, // 005DF9A8  mov ecx, 0xa8e9c0
	{ 0x005DFBB3, 0x00A8E9C0 }, // 005DFBB2  mov ecx, 0xa8e9c0
	{ 0x005DFBD7, 0x00A8E9C0 }, // 005DFBD6  mov ecx, 0xa8e9c0
	{ 0x005DFCA5, 0x00A8E9C0 }, // 005DFCA4  mov ecx, 0xa8e9c0
	{ 0x005DFCC9, 0x00A8E9C0 }, // 005DFCC8  mov ecx, 0xa8e9c0
	{ 0x005DFD91, 0x00A8E9C0 }, // 005DFD90  mov ecx, 0xa8e9c0
	{ 0x005DFDB9, 0x00A8E9C0 }, // 005DFDB8  mov ecx, 0xa8e9c0
	{ 0x005DFF01, 0x00A8E9C0 }, // 005DFF00  mov ecx, 0xa8e9c0
	{ 0x005E0054, 0x00A8E9C0 }, // 005E0053  mov ecx, 0xa8e9c0
	{ 0x005E00DC, 0x00A8E9C0 }, // 005E00DB  mov ecx, 0xa8e9c0
	{ 0x005E0A32, 0x00A8E9C0 }, // 005E0A31  mov ecx, 0xa8e9c0
	{ 0x005E0A67, 0x00A8E9C0 }, // 005E0A66  mov ecx, 0xa8e9c0
	{ 0x005E0A8E, 0x00A8E9C0 }, // 005E0A8D  mov ecx, 0xa8e9c0
	{ 0x005E0A98, 0x00A8E9C0 }, // 005E0A97  mov ecx, 0xa8e9c0
	{ 0x005E0AA6, 0x00A8E9C0 }, // 005E0AA5  mov ecx, 0xa8e9c0
	{ 0x005E0AB9, 0x00A8E9C0 }, // 005E0AB8  mov ecx, 0xa8e9c0
	{ 0x005E14A1, 0x00A8E9C0 }, // 005E14A0  mov ecx, 0xa8e9c0
	{ 0x005E15AE, 0x00A8E9C0 }, // 005E15AD  mov ecx, 0xa8e9c0
	{ 0x005E1661, 0x00A8E9C0 }, // 005E1660  mov ecx, 0xa8e9c0
	{ 0x005E16BB, 0x00A8E9C0 }, // 005E16BA  mov ecx, 0xa8e9c0
	{ 0x005E17F4, 0x00A8E9C0 }, // 005E17F3  mov ecx, 0xa8e9c0
	{ 0x005E1B07, 0x00A8E9C0 }, // 005E1B06  mov ecx, 0xa8e9c0
	{ 0x005E1BD3, 0x00A8E9C0 }, // 005E1BD2  mov ecx, 0xa8e9c0
	{ 0x005E3607, 0x00A8E9C0 }, // 005E3606  mov ecx, 0xa8e9c0
	{ 0x005E36B6, 0x00A8E9C0 }, // 005E36B5  mov ecx, 0xa8e9c0
	{ 0x005E3819, 0x00A8E9C0 }, // 005E3818  mov ecx, 0xa8e9c0
	{ 0x005E399C, 0x00A8E9C0 }, // 005E399B  mov ecx, 0xa8e9c0
	{ 0x005E7599, 0x00A8E9C0 }, // 005E7598  mov ecx, 0xa8e9c0
	{ 0x005E75B6, 0x00A8E9C0 }, // 005E75B5  mov ecx, 0xa8e9c0
	{ 0x005E75D5, 0x00A8E9C0 }, // 005E75D4  mov ecx, 0xa8e9c0
	{ 0x005E75EC, 0x00A8E9C0 }, // 005E75EB  mov ecx, 0xa8e9c0
	{ 0x005E7934, 0x00A8E9C0 }, // 005E7933  mov ecx, 0xa8e9c0
	{ 0x005E7992, 0x00A8E9C0 }, // 005E7991  mov ecx, 0xa8e9c0
	{ 0x005E79BC, 0x00A8E9C0 }, // 005E79BB  mov ecx, 0xa8e9c0
	{ 0x005E79D1, 0x00A8E9C0 }, // 005E79D0  mov ecx, 0xa8e9c0
	{ 0x005E79E4, 0x00A8E9C0 }, // 005E79E3  mov ecx, 0xa8e9c0
	{ 0x005E7A4C, 0x00A8E9C0 }, // 005E7A4B  mov ecx, 0xa8e9c0
	{ 0x005E7BA2, 0x00A8E9C0 }, // 005E7BA1  mov ecx, 0xa8e9c0
	{ 0x005E813A, 0x00A8E9C0 }, // 005E8139  mov ecx, 0xa8e9c0
	{ 0x005E8187, 0x00A8E9C0 }, // 005E8186  mov ecx, 0xa8e9c0
	{ 0x005E81A0, 0x00A8E9C0 }, // 005E819F  mov ecx, 0xa8e9c0
	{ 0x005E81D6, 0x00A8E9C0 }, // 005E81D5  mov ecx, 0xa8e9c0
	{ 0x005E82B2, 0x00A8E9C0 }, // 005E82B1  mov ecx, 0xa8e9c0
	{ 0x005E8484, 0x00A8E9C0 }, // 005E8483  mov ecx, 0xa8e9c0
	{ 0x005FB075, 0x00A8E9C0 }, // 005FB074  mov ecx, 0xa8e9c0
	{ 0x00646D5A, 0x00A8E9C0 }, // 00646D59  mov ecx, 0xa8e9c0
	{ 0x00646D7A, 0x00A8E9C0 }, // 00646D79  mov ecx, 0xa8e9c0
	{ 0x0064765F, 0x00A8E9C0 }, // 0064765E  mov ebp, 0xa8e9c0
	{ 0x00648382, 0x00A8E9C0 }, // 00648381  mov esi, 0xa8e9c0
	{ 0x00648949, 0x00A8E9C0 }, // 00648948  mov ecx, 0xa8e9c0
	{ 0x00648A40, 0x00A8E9C0 }, // 00648A3F  mov ecx, 0xa8e9c0
	{ 0x00648B35, 0x00A8E9C0 }, // 00648B34  mov ecx, 0xa8e9c0
	{ 0x00648BC9, 0x00A8E9C0 }, // 00648BC8  mov ecx, 0xa8e9c0
	{ 0x00648E9F, 0x00A8E9C0 }, // 00648E9E  mov ecx, 0xa8e9c0
	// 00648EA8 mov ecx, 0xa8e9c0: hooked by WaitForPlayers_HideName, which calls Connection_Name itself.
	{ 0x006498F1, 0x00A8E9C0 }, // 006498F0  mov ecx, 0xa8e9c0
	{ 0x006499FE, 0x00A8E9C0 }, // 006499FD  mov ecx, 0xa8e9c0
	{ 0x00649A81, 0x00A8E9C0 }, // 00649A80  mov ecx, 0xa8e9c0
	{ 0x00649B09, 0x00A8E9C0 }, // 00649B08  mov ecx, 0xa8e9c0
	{ 0x00649B8C, 0x00A8E9C0 }, // 00649B8B  mov ecx, 0xa8e9c0
	{ 0x00649C87, 0x00A8E9C0 }, // 00649C86  mov ecx, 0xa8e9c0
	{ 0x0064A19F, 0x00A8E9C0 }, // 0064A19E  mov ecx, 0xa8e9c0
	{ 0x0064A1B5, 0x00A8E9C0 }, // 0064A1B4  mov ecx, 0xa8e9c0
	{ 0x0064A1F9, 0x00A8E9C0 }, // 0064A1F8  mov ecx, 0xa8e9c0
	{ 0x0064A20F, 0x00A8E9C0 }, // 0064A20E  mov ecx, 0xa8e9c0
	{ 0x0064A5C6, 0x00A8E9C0 }, // 0064A5C5  mov ecx, 0xa8e9c0
	{ 0x0064A83E, 0x00A8E9C0 }, // 0064A83D  mov ecx, 0xa8e9c0
	{ 0x0064AC54, 0x00A8E9C0 }, // 0064AC53  mov ecx, 0xa8e9c0
	{ 0x0064AD6F, 0x00A8E9C0 }, // 0064AD6E  mov ecx, 0xa8e9c0
	{ 0x0064AD88, 0x00A8E9C0 }, // 0064AD87  mov ecx, 0xa8e9c0
	{ 0x0064ADA1, 0x00A8E9C0 }, // 0064ADA0  mov ecx, 0xa8e9c0
	{ 0x00652189, 0x00A8E9C0 }, // 00652188  mov ecx, 0xa8e9c0
	{ 0x006523C5, 0x00A8E9C0 }, // 006523C4  mov ecx, 0xa8e9c0
	{ 0x006523CF, 0x00A8E9C0 }, // 006523CE  mov ecx, 0xa8e9c0
	{ 0x006524AA, 0x00A8E9C0 }, // 006524A9  mov ecx, 0xa8e9c0
	{ 0x006524CF, 0x00A8E9C0 }, // 006524CE  mov ecx, 0xa8e9c0
	{ 0x00652512, 0x00A8E9C0 }, // 00652511  mov ecx, 0xa8e9c0
	{ 0x0065252D, 0x00A8E9C0 }, // 0065252C  mov ecx, 0xa8e9c0
	{ 0x00663A5C, 0x00A8E9C0 }, // 00663A5B  mov ecx, 0xa8e9c0
	{ 0x00663AB3, 0x00A8E9C0 }, // 00663AB2  mov ecx, 0xa8e9c0
	{ 0x00663AE0, 0x00A8E9C0 }, // 00663ADF  mov ecx, 0xa8e9c0
	{ 0x00663B21, 0x00A8E9C0 }, // 00663B20  mov ecx, 0xa8e9c0
	{ 0x006640A2, 0x00A8E9C0 }, // 006640A1  mov ecx, 0xa8e9c0
	{ 0x00664111, 0x00A8E9C0 }, // 00664110  mov ecx, 0xa8e9c0
	{ 0x00664216, 0x00A8E9C0 }, // 00664215  mov ecx, 0xa8e9c0
	{ 0x00664585, 0x00A8E9C0 }, // 00664584  mov ecx, 0xa8e9c0
	{ 0x006645AA, 0x00A8E9C0 }, // 006645A9  mov ecx, 0xa8e9c0
	{ 0x006645EB, 0x00A8E9C0 }, // 006645EA  mov ecx, 0xa8e9c0
	{ 0x00664735, 0x00A8E9C0 }, // 00664734  mov ecx, 0xa8e9c0
	{ 0x0066479E, 0x00A8E9C0 }, // 0066479D  mov ecx, 0xa8e9c0
	{ 0x00685CBD, 0x00A8E9C0 }, // 00685CBC  mov ecx, 0xa8e9c0
	{ 0x00685CD6, 0x00A8E9C0 }, // 00685CD5  mov ecx, 0xa8e9c0
	{ 0x00685CEC, 0x00A8E9C0 }, // 00685CEB  mov ecx, 0xa8e9c0
	{ 0x00685CF6, 0x00A8E9C0 }, // 00685CF5  mov ecx, 0xa8e9c0
	{ 0x00685D0F, 0x00A8E9C0 }, // 00685D0E  mov ecx, 0xa8e9c0
	{ 0x00685D23, 0x00A8E9C0 }, // 00685D22  mov ecx, 0xa8e9c0
	{ 0x00685D3D, 0x00A8E9C0 }, // 00685D3C  mov ecx, 0xa8e9c0
	{ 0x00685D56, 0x00A8E9C0 }, // 00685D55  mov ecx, 0xa8e9c0
	{ 0x00685D6C, 0x00A8E9C0 }, // 00685D6B  mov ecx, 0xa8e9c0
	{ 0x006862DE, 0x00A8E9C0 }, // 006862DD  mov ecx, 0xa8e9c0
	{ 0x006862F7, 0x00A8E9C0 }, // 006862F6  mov ecx, 0xa8e9c0
	{ 0x0068630D, 0x00A8E9C0 }, // 0068630C  mov ecx, 0xa8e9c0
	{ 0x00686317, 0x00A8E9C0 }, // 00686316  mov ecx, 0xa8e9c0
	{ 0x00686330, 0x00A8E9C0 }, // 0068632F  mov ecx, 0xa8e9c0
	{ 0x00686344, 0x00A8E9C0 }, // 00686343  mov ecx, 0xa8e9c0
	{ 0x0068635D, 0x00A8E9C0 }, // 0068635C  mov ecx, 0xa8e9c0
	{ 0x00686376, 0x00A8E9C0 }, // 00686375  mov ecx, 0xa8e9c0
	{ 0x0068638C, 0x00A8E9C0 }, // 0068638B  mov ecx, 0xa8e9c0
	{ 0x00693C3E, 0x00A8E9C0 }, // 00693C3D  mov ecx, 0xa8e9c0
	{ 0x00693C5B, 0x00A8E9C0 }, // 00693C5A  mov ecx, 0xa8e9c0
	{ 0x00693C75, 0x00A8E9C0 }, // 00693C74  mov ecx, 0xa8e9c0
	{ 0x00693CB8, 0x00A8E9C0 }, // 00693CB7  mov ecx, 0xa8e9c0
	{ 0x00693DD0, 0x00A8E9C0 }, // 00693DCF  mov ecx, 0xa8e9c0
	{ 0x0069402B, 0x00A8E9C0 }, // 0069402A  mov ecx, 0xa8e9c0
	{ 0x0069404F, 0x00A8E9C0 }, // 0069404E  mov ecx, 0xa8e9c0
	{ 0x00694059, 0x00A8E9C0 }, // 00694058  mov ecx, 0xa8e9c0
	{ 0x0069409C, 0x00A8E9C0 }, // 0069409B  mov ecx, 0xa8e9c0
	{ 0x00694346, 0x00A8E9C0 }, // 00694345  mov ecx, 0xa8e9c0
	{ 0x00694350, 0x00A8E9C0 }, // 0069434F  mov ecx, 0xa8e9c0
	{ 0x006943BE, 0x00A8E9C0 }, // 006943BD  mov ecx, 0xa8e9c0
	{ 0x006946B7, 0x00A8E9C0 }, // 006946B6  mov ecx, 0xa8e9c0
	{ 0x006948D6, 0x00A8E9C0 }, // 006948D5  mov ecx, 0xa8e9c0
	{ 0x00694974, 0x00A8E9C0 }, // 00694973  mov ecx, 0xa8e9c0
	{ 0x006949AF, 0x00A8E9C0 }, // 006949AE  mov ecx, 0xa8e9c0
	{ 0x006949F2, 0x00A8E9C0 }, // 006949F1  mov ecx, 0xa8e9c0
	{ 0x00694B80, 0x00A8E9C0 }, // 00694B7F  mov ecx, 0xa8e9c0
	{ 0x00694D23, 0x00A8E9C0 }, // 00694D22  mov ecx, 0xa8e9c0
	{ 0x00694D2D, 0x00A8E9C0 }, // 00694D2C  mov ecx, 0xa8e9c0
	{ 0x00694DCA, 0x00A8E9C0 }, // 00694DC9  mov ecx, 0xa8e9c0
	{ 0x00694EE4, 0x00A8E9C0 }, // 00694EE3  mov ecx, 0xa8e9c0
	{ 0x00694F30, 0x00A8E9C0 }, // 00694F2F  mov ecx, 0xa8e9c0
	{ 0x00694FA5, 0x00A8E9C0 }, // 00694FA4  mov ecx, 0xa8e9c0
	{ 0x0069517F, 0x00A8E9C0 }, // 0069517E  mov ecx, 0xa8e9c0
	{ 0x00697C58, 0x00A8E9C0 }, // 00697C57  mov ecx, 0xa8e9c0
	{ 0x00697D12, 0x00A8E9C0 }, // 00697D11  mov ecx, 0xa8e9c0
	{ 0x00697DCE, 0x00A8E9C0 }, // 00697DCD  mov ecx, 0xa8e9c0
	{ 0x0069AFC8, 0x00A8E9C0 }, // 0069AFC7  mov ecx, 0xa8e9c0
	{ 0x0069B002, 0x00A8E9C0 }, // 0069B001  mov ecx, 0xa8e9c0
	{ 0x0069B01B, 0x00A8E9C0 }, // 0069B01A  mov ecx, 0xa8e9c0
	{ 0x0069B06D, 0x00A8E9C0 }, // 0069B06C  mov ecx, 0xa8e9c0
	{ 0x006BC170, 0x00A8E9C0 }, // 006BC16F  mov ecx, 0xa8e9c0
	{ 0x00793C72, 0x00A8E9C0 }, // 00793C71  mov ecx, 0xa8e9c0
	{ 0x007943C9, 0x00A8E9C0 }, // 007943C8  mov ecx, 0xa8e9c0
	{ 0x00794410, 0x00A8E9C0 }, // 0079440F  mov ecx, 0xa8e9c0
	{ 0x00794445, 0x00A8E9C0 }, // 00794444  mov ecx, 0xa8e9c0
	{ 0x00794625, 0x00A8E9C0 }, // 00794624  mov ecx, 0xa8e9c0
	{ 0x00794C8E, 0x00A8E9C0 }, // 00794C8D  mov ecx, 0xa8e9c0
	{ 0x00795156, 0x00A8E9C0 }, // 00795155  mov ecx, 0xa8e9c0
	{ 0x00795CDD, 0x00A8E9C0 }, // 00795CDC  mov ecx, 0xa8e9c0
	{ 0x00795CF9, 0x00A8E9C0 }, // 00795CF8  mov ecx, 0xa8e9c0
	{ 0x00795DC2, 0x00A8E9C0 }, // 00795DC1  mov ecx, 0xa8e9c0
	{ 0x00796125, 0x00A8E9C0 }, // 00796124  mov ecx, 0xa8e9c0
	{ 0x0079622D, 0x00A8E9C0 }, // 0079622C  mov ecx, 0xa8e9c0
	{ 0x0079628C, 0x00A8E9C0 }, // 0079628B  mov ecx, 0xa8e9c0
	{ 0x007962CF, 0x00A8E9C0 }, // 007962CE  mov ecx, 0xa8e9c0
	{ 0x0079637E, 0x00A8E9C0 }, // 0079637D  mov ecx, 0xa8e9c0
	{ 0x007963CA, 0x00A8E9C0 }, // 007963C9  mov ecx, 0xa8e9c0
	{ 0x0079640B, 0x00A8E9C0 }, // 0079640A  mov ecx, 0xa8e9c0
	{ 0x00796520, 0x00A8E9C0 }, // 0079651F  mov ecx, 0xa8e9c0
	{ 0x0079669D, 0x00A8E9C0 }, // 0079669C  mov ecx, 0xa8e9c0
	{ 0x007966BA, 0x00A8E9C0 }, // 007966B9  mov ecx, 0xa8e9c0
	{ 0x007966CC, 0x00A8E9C0 }, // 007966CB  mov ecx, 0xa8e9c0
	{ 0x007966D9, 0x00A8E9C0 }, // 007966D8  mov ecx, 0xa8e9c0
	{ 0x007966E4, 0x00A8E9C0 }, // 007966E3  mov ecx, 0xa8e9c0
	{ 0x007967AA, 0x00A8E9C0 }, // 007967A9  mov ecx, 0xa8e9c0
	{ 0x007967DC, 0x00A8E9C0 }, // 007967DB  mov ecx, 0xa8e9c0
	{ 0x0079686F, 0x00A8E9C0 }, // 0079686E  mov ecx, 0xa8e9c0
	{ 0x00796915, 0x00A8E9C0 }, // 00796914  mov ecx, 0xa8e9c0
	{ 0x00796936, 0x00A8E9C0 }, // 00796935  mov ecx, 0xa8e9c0
	{ 0x00796A34, 0x00A8E9C0 }, // 00796A33  mov ecx, 0xa8e9c0
	{ 0x00796AF1, 0x00A8E9C0 }, // 00796AF0  mov ecx, 0xa8e9c0
	{ 0x00797477, 0x00A8E9C0 }, // 00797476  mov ecx, 0xa8e9c0
	{ 0x0079748F, 0x00A8E9C0 }, // 0079748E  mov ecx, 0xa8e9c0
	};

	const DispFixup DispFixups[] = {
	{ 0x00540991 }, // 8d7e28 0054098F  lea edi, [esi + 0x28]
	{ 0x00540A48 }, // 8d7e28 00540A46  lea edi, [esi + 0x28]
	{ 0x00540B10 }, // 8d7e28 00540B0E  lea edi, [esi + 0x28]
	{ 0x00540CBD }, // 8d4628 00540CBB  lea eax, [esi + 0x28]
	{ 0x00540E1D }, // 89449628 00540E1A  mov dword ptr [esi + edx*4 + 0x28], eax
	{ 0x00540E24 }, // 8b4c8628 00540E21  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x00540E3D }, // 8b4c8628 00540E3A  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x00540E4A }, // 8b4c8628 00540E47  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x00540E57 }, // 8b4c8628 00540E54  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x00540F1F }, // 8d4728 00540F1D  lea eax, [edi + 0x28]
	{ 0x00540F3A }, // 8b4cb728 00540F37  mov ecx, dword ptr [edi + esi*4 + 0x28]
	{ 0x00540F3E }, // 8d5cb728 00540F3B  lea ebx, [edi + esi*4 + 0x28]
	{ 0x00540FB0 }, // 8b448128 00540FAD  mov eax, dword ptr [ecx + eax*4 + 0x28]
	{ 0x00540FD2 }, // 8d5128 00540FD0  lea edx, [ecx + 0x28]
	{ 0x00540FED }, // 8b448128 00540FEA  mov eax, dword ptr [ecx + eax*4 + 0x28]
	{ 0x00541012 }, // 8d5128 00541010  lea edx, [ecx + 0x28]
	{ 0x0054102D }, // 8b448128 0054102A  mov eax, dword ptr [ecx + eax*4 + 0x28]
	{ 0x00541081 }, // 8d7128 0054107F  lea esi, [ecx + 0x28]
	{ 0x005410CE }, // 8b548128 005410CB  mov edx, dword ptr [ecx + eax*4 + 0x28]
	{ 0x005410DA }, // 8b448128 005410D7  mov eax, dword ptr [ecx + eax*4 + 0x28]
	{ 0x00541542 }, // 8d5628 00541540  lea edx, [esi + 0x28]
	{ 0x0054156A }, // 8d5e28 00541568  lea ebx, [esi + 0x28]
	{ 0x005415A6 }, // 8b4c8628 005415A3  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x0054162E }, // 8b4c8628 0054162B  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x0054163A }, // 8b548e28 00541637  mov edx, dword ptr [esi + ecx*4 + 0x28]
	{ 0x00541B7C }, // 8d5e28 00541B7A  lea ebx, [esi + 0x28]
	{ 0x00541BA9 }, // 8b4cae28 00541BA6  mov ecx, dword ptr [esi + ebp*4 + 0x28]
	{ 0x00541BC8 }, // 8b4cae28 00541BC5  mov ecx, dword ptr [esi + ebp*4 + 0x28]
	{ 0x00541BD5 }, // 8b4cae28 00541BD2  mov ecx, dword ptr [esi + ebp*4 + 0x28]
	{ 0x00541EA1 }, // 8d7e28 00541E9F  lea edi, [esi + 0x28]
	{ 0x00541F8F }, // 8b4cae28 00541F8C  mov ecx, dword ptr [esi + ebp*4 + 0x28]
	{ 0x0054213E }, // 8b4c8628 0054213B  mov ecx, dword ptr [esi + eax*4 + 0x28]
	{ 0x0054222E }, // 8d7e28 0054222C  lea edi, [esi + 0x28]
	{ 0x0054229C }, // 8b548628 00542299  mov edx, dword ptr [esi + eax*4 + 0x28]
	{ 0x00542381 }, // 8b448628 0054237E  mov eax, dword ptr [esi + eax*4 + 0x28]
	{ 0x00542394 }, // 8d5628 00542392  lea edx, [esi + 0x28]
	{ 0x005423F1 }, // 8b448628 005423EE  mov eax, dword ptr [esi + eax*4 + 0x28]
	{ 0x00542404 }, // 8d5628 00542402  lea edx, [esi + 0x28]
	{ 0x00542463 }, // 8d5e28 00542461  lea ebx, [esi + 0x28]
	{ 0x005424A7 }, // 8b4c8128 005424A4  mov ecx, dword ptr [ecx + eax*4 + 0x28]
	{ 0x00542535 }, // 8d7d28 00542533  lea edi, [ebp + 0x28]
	// Not memory operands with an index, found by hand:
	{ 0x00541051 }, // 83c128 0054104F  add ecx, 0x28              (Connection_Index walks the list)
	{ 0x00541E60 }, // 8b4e28 00541E5E  mov ecx, dword ptr [esi + 0x28]  (Service reads Connection[0])
	// Manager methods outside 0x540000-0x542800 (vtable 0x7EC16C, debug print 0x542620):
	{ 0x00542939 }, // 8d5f28 00542937  lea ebx, [edi + 0x28]   (debug print loop)
	{ 0x00542ED5 }, // 8d5e28 00542ED3  lea ebx, [esi + 0x28]   (vtable method 0x542EC0)
	{ 0x00543013 }, // 8b448128 00543010  mov eax, dword ptr [ecx + eax*4 + 0x28]  (vtable method 0x542FE0)
	};

	constexpr DWORD CtorCountAddr   = 0x54099B; // 0054099A mov ecx, 7 ; rep stosd clears Connection[]
	constexpr DWORD CreateLimitAddr = 0x540DD3; // 00540DD0 cmp dword ptr [esi+0x44], 7

	// The debug print loop (0x542620) walks a parallel per-connection array at 0xA8DB7C using
	// ebx = &Connection[i] plus (0xA8DB54 - this), set up by "mov eax, 0xA8DB54; sub eax, edi".
	// With the list now at this-0x30 instead of this+0x28 the constant must grow by 0x58.
	constexpr DWORD ParallelBaseAddr = 0x542924; // 00542923 mov eax, 0xa8db54
	constexpr DWORD ParallelBase     = 0xA8DB54;

	/*
	*  Per-connection tables of the multiplayer queue code, all sized for 7 remote players.
	*  With more than 7 connections, entries 7.. overwrite the globals that follow (seen as a
	*  load-wait stall: "Player ready" counted for only some players, then PORT_UNREACHABLE).
	*
	*    Timing   0xAFA358  7 x 0x18  last frame / max ahead / ... per connection (load wait,
	*                                 queue timing); passed by address to 0x648710/0x64A0C0/0x64C380
	*    Snapshot 0xAFA278  7 x 0x18  copy of Timing made by the wait dialog (0x648C1F)
	*    Delay    0xA8DB7C  7 x 4     per-connection response delay (0x652110, 0x55D5D0); the
	*                                 debug print walks it via ParallelBase (see above)
	*
	*  Each moves into a DLL array of SPAWNER_MAX_PLAYERS - 1 entries; rows are { operand address, original value }.
	*  Original values inside the table map to the same offset; End rows (loop bounds just
	*  past the table) map to the same distance past the new end.
	*/
	constexpr int   TableCount  = NewCount;
	constexpr DWORD EntrySize   = 0x18;
	constexpr DWORD TimingOld   = 0xAFA358;
	constexpr DWORD SnapshotOld = 0xAFA278;
	constexpr DWORD DelayOld    = 0xA8DB7C;

	alignas(16) BYTE TimingNew[TableCount * EntrySize];
	alignas(16) BYTE SnapshotNew[TableCount * EntrySize];
	alignas(16) DWORD DelayNew[TableCount];

	struct TableFixup { DWORD Address; DWORD Original; DWORD OldBase; DWORD OldSize; BYTE* NewBase; DWORD NewSize; };

	constexpr DWORD TimingSize   = OldCount * EntrySize;
	constexpr DWORD SnapshotSize = OldCount * EntrySize;
	constexpr DWORD DelaySize    = OldCount * 4;

	#define TIMING(a, v)   { a, v, TimingOld,   TimingSize,   TimingNew,   sizeof(TimingNew) }
	#define SNAPSHOT(a, v) { a, v, SnapshotOld, SnapshotSize, SnapshotNew, sizeof(SnapshotNew) }
	#define DELAY(a, v)    { a, v, DelayOld,    DelaySize,    reinterpret_cast<BYTE*>(DelayNew), sizeof(DelayNew) }

	const TableFixup TableFixups[] = {
		TIMING(0x00646DC1, 0x00AFA360),   // 00646DC0  mov eax, 0xafa360            (reset loop, count below)
		TIMING(0x00646E00, 0x00AFA36C),   // 00646DFD  mov [ecx*8 + 0xafa36c], eax
		TIMING(0x00647826, 0x00AFA35C),   // 00647825  mov eax, 0xafa35c            (init loop)
		TIMING(0x00647843, 0x00AFA404),   // 00647842  cmp eax, 0xafa404            (end)
		TIMING(0x00647932, 0x00AFA358),   // 00647931  push 0xafa358
		TIMING(0x00647B16, 0x00AFA358),   // 00647B15  mov edx, 0xafa358
		TIMING(0x00647B25, 0x00AFA400),   // 00647B23  cmp edx, 0xafa400            (end)
		TIMING(0x00647CA0, 0x00AFA368),   // 00647C9F  mov ebp, 0xafa368
		TIMING(0x0064804D, 0x00AFA358),   // 0064804C  push 0xafa358
		TIMING(0x00648223, 0x00AFA358),   // 00648222  push 0xafa358
		TIMING(0x006484FC, 0x00AFA358),   // 006484FB  push 0xafa358
		TIMING(0x006485F7, 0x00AFA358),   // 006485F6  mov ebp, 0xafa358
		TIMING(0x00648633, 0x00AFA358),   // 00648630  mov eax, [edx*8 + 0xafa358]
		// 0064B546 cmp eax, 0xafa358 is the end of an unrelated 8-entry array at 0xAFA338.
		SNAPSHOT(0x00646D21, 0x00AFA280), // 00646D20  mov eax, 0xafa280            (reset loop, count below)
		SNAPSHOT(0x00648C20, 0x00AFA278), // 00648C1F  mov eax, 0xafa278            (copy loop, runs NumConnections times)
		SNAPSHOT(0x0064A86D, 0x00AFA284), // 0064A86A  sub ebp, [ecx*8 + 0xafa284]
		SNAPSHOT(0x0064A90E, 0x00AFA28C), // 0064A90B  mov eax, [eax*8 + 0xafa28c]
		DELAY(0x0055D5D1, 0x00A8DB7C),    // 0055D5D0  mov edi, 0xa8db7c
		DELAY(0x00647B11, 0x00A8DB7C),    // 00647B10  mov edi, 0xa8db7c            (rep stosd, count below)
		DELAY(0x00652123, 0x00A8DB7C),    // 00652120  mov [esi*4 + 0xa8db7c], 0
		DELAY(0x006521B5, 0x00A8DB7C),    // 006521B2  mov [esi*4 + 0xa8db7c], eax
	};

	#undef TIMING
	#undef SNAPSHOT
	#undef DELAY

	// Literal 7s that size loops over these tables (32-bit immediates).
	const DWORD TableCountSites[] = {
		0x00646D26, // 00646D25  mov edx, 7   (Snapshot reset)
		0x00646DC6, // 00646DC5  mov edx, 7   (Timing reset)
		0x00647B0A, // 00647B09  mov ecx, 7   (Delay rep stosd)
	};

	DWORD MapTableValue(const TableFixup& f)
	{
		const DWORD off = f.Original - f.OldBase;
		const DWORD newBase = reinterpret_cast<DWORD>(f.NewBase);
		return off >= f.OldSize ? newBase + f.NewSize + (off - f.OldSize) : newBase + off;
	}
}

IPXManagerClass* IPXConnections::Instance()
{
	return Current;
}

bool IPXConnections::Apply()
{
	// Report every mismatch (usually a hook on one of these instructions), then give up.
	int bad = 0;
	for (const auto& f : AbsFixups)
	{
		if (*reinterpret_cast<const DWORD*>(f.Address) != f.Original)
		{
			Debug::Log("[Spawner] IPXConnections: unexpected value at 0x%08X (expected 0x%08X)\n", f.Address, f.Original);
			++bad;
		}
	}

	for (const auto& f : DispFixups)
	{
		if (*reinterpret_cast<const BYTE*>(f.Address) != OldArrayOff)
		{
			Debug::Log("[Spawner] IPXConnections: unexpected displacement at 0x%08X\n", f.Address);
			++bad;
		}
	}

	for (const auto& f : TableFixups)
	{
		if (*reinterpret_cast<const DWORD*>(f.Address) != f.Original)
		{
			Debug::Log("[Spawner] IPXConnections: unexpected table address at 0x%08X (expected 0x%08X)\n", f.Address, f.Original);
			++bad;
		}
	}

	for (const DWORD a : TableCountSites)
	{
		if (*reinterpret_cast<const DWORD*>(a) != OldCount)
		{
			Debug::Log("[Spawner] IPXConnections: unexpected table count at 0x%08X\n", a);
			++bad;
		}
	}

	if (bad)
	{
		Debug::Log("[Spawner] IPXConnections: %d unexpected site(s) - not patching, 8 players max\n", bad);
		return false;
	}

	if (*reinterpret_cast<const DWORD*>(CtorCountAddr) != OldCount
		|| *reinterpret_cast<const BYTE*>(CreateLimitAddr) != OldCount
		|| *reinterpret_cast<const DWORD*>(ParallelBaseAddr) != ParallelBase)
	{
		Debug::Log("[Spawner] IPXConnections: unexpected connection limits - not patching\n");
		return false;
	}

	// Move the (already constructed, not yet initialised) object and its connection list.
	BYTE* newThis = Block + FrontSpace;
	std::memcpy(newThis, reinterpret_cast<const void*>(OldBase), ObjectSize);
	std::memcpy(Block, reinterpret_cast<const void*>(OldBase + OldArrayOff), OldCount * sizeof(DWORD));
	std::memset(newThis + OldArrayOff, 0, OldCount * sizeof(DWORD)); // old slot area is unused now

	for (const auto& f : AbsFixups)
		Patch::Apply_TYPED<DWORD>(f.Address, { reinterpret_cast<DWORD>(newThis) + (f.Original - OldBase) });

	for (const auto& f : DispFixups)
		Patch::Apply_TYPED<BYTE>(f.Address, { NewArrayDisp });

	Patch::Apply_TYPED<DWORD>(CtorCountAddr, { (DWORD)NewCount });
	Patch::Apply_TYPED<BYTE>(CreateLimitAddr, { (BYTE)NewCount });
	// Per-connection tables (all still zero / unused at this point; the game resets them per session).
	std::memcpy(TimingNew, reinterpret_cast<const void*>(TimingOld), TimingSize);
	std::memcpy(SnapshotNew, reinterpret_cast<const void*>(SnapshotOld), SnapshotSize);
	std::memcpy(DelayNew, reinterpret_cast<const void*>(DelayOld), DelaySize);

	for (const auto& f : TableFixups)
		Patch::Apply_TYPED<DWORD>(f.Address, { MapTableValue(f) });

	for (const DWORD a : TableCountSites)
		Patch::Apply_TYPED<DWORD>(a, { (DWORD)TableCount });

	// Debug print: [&Connection[i] + (base - this)] must reach DelayNew[i]; &Connection[i] = this - 0x30 + 4i.
	Patch::Apply_TYPED<DWORD>(ParallelBaseAddr, { reinterpret_cast<DWORD>(DelayNew) + FrontSpace });

	Current = reinterpret_cast<IPXManagerClass*>(newThis);

	Debug::Log("[Spawner] IPXConnections: manager moved to 0x%08X, %u + %u fixups, %d connections; %u table fixups\n",
		reinterpret_cast<DWORD>(newThis), (unsigned)std::size(AbsFixups), (unsigned)std::size(DispFixups), NewCount,
		(unsigned)(std::size(TableFixups) + std::size(TableCountSites)));
	return true;
}
