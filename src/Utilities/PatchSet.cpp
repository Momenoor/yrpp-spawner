#include "PatchSet.h"

#include "Debug.h"
#include "Patch.h"

#include <cstring>

namespace
{
	template <typename T>
	std::vector<BYTE> Bytes(T value)
	{
		std::vector<BYTE> out(sizeof(T));
		std::memcpy(out.data(), &value, sizeof(T));
		return out;
	}
}

PatchSet& PatchSet::Dword(DWORD address, DWORD original, DWORD value)
{
	Entries.push_back({ address, Bytes(original), Bytes(value) });
	return *this;
}

PatchSet& PatchSet::Byte(DWORD address, BYTE original, BYTE value)
{
	Entries.push_back({ address, Bytes(original), Bytes(value) });
	return *this;
}

PatchSet& PatchSet::Expect(DWORD address, std::initializer_list<BYTE> original)
{
	Entries.push_back({ address, std::vector<BYTE>(original), {} });
	return *this;
}

PatchSet& PatchSet::ExpectTable(DWORD address, const DWORD* original, int count)
{
	auto p = reinterpret_cast<const BYTE*>(original);
	Entries.push_back({ address, std::vector<BYTE>(p, p + count * 4), {} });
	return *this;
}

bool PatchSet::Apply()
{
	int bad = 0;
	for (const auto& e : Entries)
	{
		if (std::memcmp(reinterpret_cast<const void*>(e.Address), e.Original.data(), e.Original.size()) != 0)
		{
			Debug::Log("[Spawner] %s: unexpected bytes at 0x%08X\n", Name, e.Address);
			++bad;
		}
	}

	if (bad)
	{
		Debug::Log("[Spawner] %s: %d mismatch(es), nothing patched\n", Name, bad);
		return false;
	}

	for (auto& e : Entries)
	{
		if (e.Value.empty())
			continue;
		Patch patch = { e.Address, static_cast<DWORD>(e.Value.size()), e.Value.data() };
		patch.Apply();
	}

	return true;
}
