#include "DialogTemplate.h"

#include <cstring>

namespace
{
	// sz_Or_Ord: 0xFFFF + ordinal, or a zero-terminated UTF-16 string.
	size_t SkipSzOrOrd(const BYTE* p)
	{
		auto w = reinterpret_cast<const WORD*>(p);
		if (*w == 0xFFFF)
			return 4;
		size_t n = 0;
		while (w[n])
			++n;
		return (n + 1) * 2;
	}

	size_t Align4(size_t n) { return (n + 3) & ~size_t(3); }
}

bool DialogTemplate::Parse(const BYTE* src)
{
	Items.clear();
	Header.clear();
	if (!src)
		return false;

	auto w = reinterpret_cast<const WORD*>(src);
	Ex = (w[0] == 1 && w[1] == 0xFFFF);

	const DWORD style = *reinterpret_cast<const DWORD*>(src + (Ex ? 12 : 0));
	const WORD count = *reinterpret_cast<const WORD*>(src + CountOffset());

	size_t pos = Ex ? 26 : 18;          // fixed header
	pos += SkipSzOrOrd(src + pos);      // menu
	pos += SkipSzOrOrd(src + pos);      // class
	pos += SkipSzOrOrd(src + pos);      // title
	if (style & DS_SETFONT)
	{
		pos += Ex ? 6 : 2;              // point size (+ weight, italic, charset)
		pos += SkipSzOrOrd(src + pos);  // typeface
	}
	Header.assign(src, src + pos);

	for (int i = 0; i < count; ++i)
	{
		pos = Align4(pos);
		const size_t begin = pos;
		size_t end = pos + ItemHeaderSize();
		end += SkipSzOrOrd(src + end);  // class
		end += SkipSzOrOrd(src + end);  // title
		const WORD extra = *reinterpret_cast<const WORD*>(src + end);
		if (Ex)
			end += 2 + extra;           // count, then that many bytes
		else
			end += extra ? extra : 2;   // first WORD is the size including itself

		Item item;
		item.Raw.assign(src + begin, src + end);
		const short* rect = reinterpret_cast<const short*>(src + begin + RectOffset());
		item.X = rect[0]; item.Y = rect[1]; item.CX = rect[2]; item.CY = rect[3];
		item.Id = Ex
			? *reinterpret_cast<const DWORD*>(src + begin + IdOffset())
			: *reinterpret_cast<const WORD*>(src + begin + IdOffset());
		Items.push_back(std::move(item));
		pos = end;
	}

	return true;
}

std::vector<BYTE> DialogTemplate::Build() const
{
	std::vector<BYTE> out(Header);
	*reinterpret_cast<WORD*>(out.data() + CountOffset()) = static_cast<WORD>(Items.size());

	for (const auto& item : Items)
	{
		out.resize(Align4(out.size()));
		const size_t at = out.size();
		out.insert(out.end(), item.Raw.begin(), item.Raw.end());

		const short rect[4] = { item.X, item.Y, item.CX, item.CY };
		std::memcpy(out.data() + at + RectOffset(), rect, sizeof(rect));
		if (Ex)
			std::memcpy(out.data() + at + IdOffset(), &item.Id, 4);
		else
		{
			const WORD id = static_cast<WORD>(item.Id);
			std::memcpy(out.data() + at + IdOffset(), &id, 2);
		}
	}

	return out;
}

int DialogTemplate::IndexOf(DWORD id) const
{
	for (size_t i = 0; i < Items.size(); ++i)
		if (Items[i].Id == id)
			return static_cast<int>(i);
	return -1;
}

DialogTemplate::Item* DialogTemplate::Find(DWORD id)
{
	const int i = IndexOf(id);
	return i < 0 ? nullptr : &Items[i];
}
