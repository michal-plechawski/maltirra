//	Altirra - Atari 800/800XL/5200 emulator
//	Copyright (C) 2009-2010 Avery Lee
//
//	This program is free software; you can redistribute it and/or modify
//	it under the terms of the GNU General Public License as published by
//	the Free Software Foundation; either version 2 of the License, or
//	(at your option) any later version.
//
//	This program is distributed in the hope that it will be useful,
//	but WITHOUT ANY WARRANTY; without even the implied warranty of
//	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//	GNU General Public License for more details.
//
//	You should have received a copy of the GNU General Public License
//	along with this program; if not, write to the Free Software
//	Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <stdafx.h>
#include <at/atnativeui/dialog.h>
#include <lightpensettings.h>
#include "resource.h"
#include "inputcontroller.h"

class ATUIDialogLightPen : public VDDialogFrameW32 {
public:
	ATUIDialogLightPen(ATLightPenPort *lpp);

protected:
	bool OnLoaded();
	void OnDataExchange(bool write);

	ATLightPenPort *mpLPP;
};

ATUIDialogLightPen::ATUIDialogLightPen(ATLightPenPort *lpp)
	: VDDialogFrameW32(IDD_LIGHTPEN)
	, mpLPP(lpp)
{
}

bool ATUIDialogLightPen::OnLoaded() {
	UDSetRange(IDC_GUN_HSPIN, -64, 64);
	UDSetRange(IDC_GUN_VSPIN, 64, -64);
	UDSetRange(IDC_PEN_HSPIN, -64, 64);
	UDSetRange(IDC_PEN_VSPIN, 64, -64);

	for (int i = 0; i < 3; ++i)
		CBAddString(IDC_NOISE_MODE, ATGetLightPenNoiseModeLabel(i));

	OnDataExchange(false);
	SetFocusToControl(IDC_HVALUE);
	return true;
}

void ATUIDialogLightPen::OnDataExchange(bool write) {
	if (write) {
		VDStringW gunX, gunY, penX, penY;
		GetControlText(IDC_GUN_HVALUE, gunX);
		GetControlText(IDC_GUN_VVALUE, gunY);
		GetControlText(IDC_PEN_HVALUE, penX);
		GetControlText(IDC_PEN_VVALUE, penY);
		ATLightPenSettings settings;
		unsigned invalidField = 0xFFFFFFFFU;
		if (!ATParseLightPenSettings(gunX.c_str(), gunY.c_str(), penX.c_str(), penY.c_str(), CBGetSelectedIndex(IDC_NOISE_MODE), settings, &invalidField)) {
			static const uint32 kControlIds[] = { IDC_GUN_HVALUE, IDC_GUN_VVALUE, IDC_PEN_HVALUE, IDC_PEN_VVALUE, IDC_NOISE_MODE };
			FailValidation(kControlIds[std::min<unsigned>(invalidField, 4)]);
		} else if (!ATApplyLightPenSettings(*mpLPP, settings))
			FailValidation(IDC_NOISE_MODE);
	} else {
		const auto settings = ATGetLightPenSettings(*mpLPP);

		SetControlTextF(IDC_GUN_HVALUE, L"%d", settings.mGunAdjust.x);
		SetControlTextF(IDC_GUN_VVALUE, L"%d", settings.mGunAdjust.y);
		SetControlTextF(IDC_PEN_HVALUE, L"%d", settings.mPenAdjust.x);
		SetControlTextF(IDC_PEN_VVALUE, L"%d", settings.mPenAdjust.y);

		CBSetSelectedIndex(IDC_NOISE_MODE, (int)settings.mNoiseMode);
	}
}

void ATUIShowDialogLightPen(VDGUIHandle h, ATLightPenPort *lpp) {
	ATUIDialogLightPen dlg(lpp);

	dlg.ShowDialog(h);
}
