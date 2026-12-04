#pragma once

#include <windows.h>
#include <vector>

// Editable copy of a Win32 dialog resource (DLGTEMPLATE or DLGTEMPLATEEX).
// Parse() splits it into the header and the items; items can be moved, resized, added or
// removed, and Build() writes a new template (DWORD-aligned) for CreateDialogIndirectParam.
class DialogTemplate
{
public:
	struct Item
	{
		DWORD Id = 0;
		short X = 0, Y = 0, CX = 0, CY = 0;
		std::vector<BYTE> Raw; // the item as in the resource: header, class, title, creation data
	};

	bool Parse(const BYTE* src);
	std::vector<BYTE> Build() const;

	Item* Find(DWORD id);
	int IndexOf(DWORD id) const;
	DWORD MaxId() const { return Ex ? 0xFFFFFFFEu : 0xFFFEu; }

	std::vector<Item> Items;

private:
	bool Ex = false;
	std::vector<BYTE> Header;

	size_t CountOffset() const { return Ex ? 16 : 8; }   // cDlgItems in the header
	size_t ItemHeaderSize() const { return Ex ? 24 : 18; }
	size_t RectOffset() const { return Ex ? 12 : 8; }    // x, y, cx, cy in an item
	size_t IdOffset() const { return Ex ? 20 : 16; }     // DWORD (EX) or WORD id in an item
};
