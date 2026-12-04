/**
*  yrpp-spawner – player-count extension: dialogs with one row per player (see the header).
*
*  The game creates dialogs from resources in two places, both of which load the template with
*  0x4A3B40 and then call CreateDialogIndirectParamA; the hooks below hand it a rebuilt template:
*    0x775700 (e.g. "waiting for players" 0xEA)   dialog ID in EBX at 0x77573A
*    0x622650 (e.g. score 0x108, diplomacy 0x73)  dialog ID in EBP at 0x62267F
*/

#include "Spawner.RowDialog.h"

#include <Utilities/DialogTemplate.h>
#include <Utilities/Debug.h>
#include <Utilities/Macro.h>

#include <algorithm>

namespace
{
	std::vector<RowDialog*>& Registry()
	{
		static std::vector<RowDialog*> dialogs;
		return dialogs;
	}
}

void RowDialog::Init(const Spec& spec)
{
	Info = spec;
	OldIds.assign(spec.OldIds, spec.OldIds + spec.Columns * OldRows);
	Ids.assign(spec.Columns * Rows, NoId);

	for (int c = 0; c < spec.Columns; ++c)
	{
		for (int r = 0; r < Rows; ++r)
		{
			Ids[c * Rows + r] = r < OldRows
				? OldIds[c * OldRows + r]
				: spec.NewIdBase + (r - OldRows) * spec.Columns + c;
		}
	}

	Info.OldIds = OldIds.data();
	if (std::find(Registry().begin(), Registry().end(), this) == Registry().end())
		Registry().push_back(this);
}

void RowDialog::FillColumn(int column, DWORD* table) const
{
	for (int r = 0; r < Rows; ++r)
		table[r] = Id(column, r);
}

bool RowDialog::Build(const BYTE* pTemplate)
{
	DialogTemplate dlg;
	if (!dlg.Parse(pTemplate))
		return false;

	const int cols = Info.Columns;

	// Item index of every original cell.
	std::vector<int> cell(cols * OldRows, -1);
	for (int c = 0; c < cols; ++c)
	{
		for (int r = 0; r < OldRows; ++r)
		{
			const DWORD id = Id(c, r);
			if (id == NoId)
				continue;
			cell[c * OldRows + r] = dlg.IndexOf(id);
			if (cell[c * OldRows + r] < 0)
			{
				Debug::Log("[Spawner] %s: control 0x%X not in dialog 0x%X\n", Info.Name, id, Info.DialogId);
				return false;
			}
		}
		if (cell[c * OldRows + OldRows - 1] < 0)
		{
			Debug::Log("[Spawner] %s: column %d has no control in row 8\n", Info.Name, c);
			return false;
		}
	}

	// New IDs must be free.
	for (int c = 0; c < cols; ++c)
	{
		for (int r = OldRows; r < Rows; ++r)
		{
			const DWORD id = Id(c, r);
			if (id > dlg.MaxId() || dlg.IndexOf(id) >= 0)
			{
				Debug::Log("[Spawner] %s: new control ID 0x%X is not free\n", Info.Name, id);
				return false;
			}
		}
	}

	// Old row step: rows 7 and 8 of the first column. Every column must be evenly spaced.
	const short oldStep = static_cast<short>(dlg.Items[cell[OldRows - 1]].Y - dlg.Items[cell[OldRows - 2]].Y);
	if (oldStep <= 0)
		return false;

	std::vector<int> baseY(cols), tallest(cols, 0);
	for (int c = 0; c < cols; ++c)
	{
		bool haveBase = false;
		for (int r = 0; r < OldRows; ++r)
		{
			const int i = cell[c * OldRows + r];
			if (i < 0)
				continue;
			const auto& item = dlg.Items[i];
			const int base = item.Y - r * oldStep;
			if (!haveBase)
			{
				baseY[c] = base;
				haveBase = true;
			}
			else if (base != baseY[c])
			{
				Debug::Log("[Spawner] %s: rows of column %d are not evenly spaced\n", Info.Name, c);
				return false;
			}
			tallest[c] = std::max<int>(tallest[c], item.CY);
		}
	}

	// Largest step (<= old) with which every column's last row ends above Bottom.
	short step = oldStep;
	auto fits = [&](short s) {
		for (int c = 0; c < cols; ++c)
			if (baseY[c] + (Rows - 1) * s + std::min<int>(tallest[c], s) > Info.Bottom)
				return false;
		return true;
	};
	while (step > 6 && !fits(step))
		--step;
	if (!fits(step))
	{
		Debug::Log("[Spawner] %s: %d rows do not fit above y=%d\n", Info.Name, Rows, Info.Bottom);
		return false;
	}

	// Move rows 0..7.
	for (int c = 0; c < cols; ++c)
	{
		for (int r = 0; r < OldRows; ++r)
		{
			const int i = cell[c * OldRows + r];
			if (i < 0)
				continue;
			auto& item = dlg.Items[i];
			item.Y = static_cast<short>(item.Y - r * (oldStep - step));
			item.CY = std::min(item.CY, step);
		}
	}

	// Rows 8..: copies of row 7, column by column (keeps each row's z-order as in row 7).
	for (int r = OldRows; r < Rows; ++r)
	{
		for (int c = 0; c < cols; ++c)
		{
			DialogTemplate::Item item = dlg.Items[cell[c * OldRows + OldRows - 1]];
			item.Id = Id(c, r);
			item.Y = static_cast<short>(item.Y + (r - (OldRows - 1)) * step);
			dlg.Items.push_back(std::move(item));
		}
	}

	Template = dlg.Build();
	Debug::Log("[Spawner] %s: dialog 0x%X has %d rows, %d units apart (was %d)\n",
		Info.Name, Info.DialogId, Rows, step, oldStep);
	return true;
}

const BYTE* RowDialog::Replace(int dialogId, const BYTE* pTemplate)
{
	for (auto* d : Registry())
	{
		if (d->Info.DialogId != dialogId)
			continue;
		if (d->Failed)
			return pTemplate;
		if (d->Template.empty() && !d->Build(pTemplate))
		{
			// The game tables are already long enough; rows 9.. simply have no controls
			// (GetDlgItem returns null and the game skips them).
			Debug::Log("[Spawner] %s: keeping the original dialog\n", d->Info.Name);
			d->Failed = true;
			return pTemplate;
		}
		return d->Template.data();
	}
	return pTemplate;
}

// 0077572B  call 0x4A3B40          ; eax = template of dialog ebx
// 0077573A  mov edx, [0xB72F50]    ; then CreateDialogIndirectParamA(..., eax, ...)
DEFINE_HOOK(0x77573A, Dialog_Create_PlayerRows_A, 0x6)
{
	GET(const int, dialogId, EBX);
	GET(const BYTE*, pTemplate, EAX);
	R->EAX(RowDialog::Replace(dialogId, pTemplate));
	return 0;
}

// 0062266C  call 0x4A3B40          ; eax = template of dialog ebp (low word)
// 0062267F  mov ecx, [0xB72F50]    ; then CreateDialogIndirectParamA(..., eax, ...)
DEFINE_HOOK(0x62267F, Dialog_Create_PlayerRows_B, 0x6)
{
	GET(const int, dialogId, EBP);
	GET(const BYTE*, pTemplate, EAX);
	R->EAX(RowDialog::Replace(dialogId, pTemplate));
	return 0;
}
