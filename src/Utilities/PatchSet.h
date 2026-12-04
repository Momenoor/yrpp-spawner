#pragma once

#include <windows.h>
#include <initializer_list>
#include <vector>

// A group of code patches that is applied all-or-nothing: every original value is checked
// first and, if any differs (unknown executable, or someone else patched it), nothing is
// written and the differences are logged.
//
//   PatchSet("ScoreDialog")
//     .Dword(0x5C9DEC, 0x82FD60, newTable)  // 32-bit operand inside an instruction
//     .Byte(0x657E30, 0x20, 0x28)           // 8-bit immediate
//     .Expect(0x5CA110, { 0xA1 })           // only check (e.g. where a hook goes)
//     .Apply();
class PatchSet
{
public:
	explicit PatchSet(const char* name) : Name(name) { }

	PatchSet& Dword(DWORD address, DWORD original, DWORD value);
	PatchSet& Byte(DWORD address, BYTE original, BYTE value);
	PatchSet& Expect(DWORD address, std::initializer_list<BYTE> original);
	PatchSet& ExpectTable(DWORD address, const DWORD* original, int count); // DWORD table, check only

	// Returns false (and patches nothing) if any original value differs.
	bool Apply();

private:
	struct Entry
	{
		DWORD Address;
		std::vector<BYTE> Original;
		std::vector<BYTE> Value; // empty: check only
	};

	const char* Name;
	std::vector<Entry> Entries;
};
