// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2014 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.

#include <at/atcore/propertyset.h>
#include <uiconfgeneric.h>
#include "uiconfmodem.h"
#include <algorithm>
#include <cwchar>
#include <iterator>

namespace {
constexpr const wchar_t *kTerminalTypes[] = {
	L"ansi", L"dec-vt52", L"dec-vt100", L"vt52", L"vt100", L"vt102", L"vt320"
};
constexpr const wchar_t *kNetworkModeLabels[] = {
	L"Disabled - no audio or delays",
	L"Minimal - simulate dialing but skip handshaking phase",
	L"Full - simulate dialing and handshaking"
};
constexpr const wchar_t *kNetworkModeValues[] = { L"none", L"minimal", L"full" };

constexpr sint32 kConnectionSpeeds[] = {
	300, 600, 1200, 2400, 4800, 7200, 9600, 12000, 14400, 19200, 38400, 57600, 115200, 230400
};
}

IATUIConfigStringDropDownView& ATUIAddModemTermType(IATUIConfigView& view) {
	auto& termType = view.AddStringDropDown();
	termType.SetLabel(L"Negotiate terminal type").SetTag("termtype").SetDefault(L"");
	termType.AddChoice(L"", L"(None)");
	for (const wchar_t *term : kTerminalTypes)
		termType.AddChoice(term, term);
	return termType;
}

void ATUIAddModemNetworkMode(IATUIConfigView& view) {
	auto& mode = view.AddIntDropDown();
	mode.SetLabel(L"Network simulation").SetTag("netmode").SetDefault(2);
	for (sint32 i = 0; i < 3; ++i)
		mode.AddChoice(i, kNetworkModeLabels[i]);
	mode.SetReadMapping([](const ATPropertySet& props) {
		const wchar_t *value = props.GetString("netmode", L"full");
		for (sint32 i = 0; i < 3; ++i)
			if (!wcscmp(value, kNetworkModeValues[i]))
				return i;
		return 2;
	});
	mode.SetWriteMapping([](ATPropertySet& props, sint32 value) {
		if (value < 0 || value >= 3)
			value = 2;
		props.SetString("netmode", kNetworkModeValues[value]);
	});
}

void ATUIAddModemCommonSettings(IATUIConfigView& view, bool includeUnthrottled, bool includeNetworkMode, vdfunction<void(IATUIConfigView&)> addExtra, bool enableUnthrottled) {
	auto& telnet = view.AddCheckbox();
	telnet.SetText(L"Emulate &Telnet protocol").SetTag("telnet").SetDefault(true);

	view.AddCheckbox()
		.SetText(L"Automatic CR/LF conversion (disables binary transfers)")
		.SetHelp(L"Improves compatibility and automatically disables on a received end-of-line.")
		.SetTag("telnetlf").SetDefault(true).SetEnableExpr([&telnet] { return telnet.GetValue(); });

	auto& outbound = view.AddCheckbox();
	outbound.SetText(L"Allow &outbound connections").SetTag("outbound").SetDefault(true);

	ATUIAddModemTermType(view).SetEnableExpr([&outbound] { return outbound.GetValue(); });
	// This flag is a UI-only projection of port > 0. The integer field owns
	// the stored property so disabling listening removes it transactionally.
	auto& accept = view.AddCheckbox();
	accept.SetText(L"&Accept incoming connections on port (1024-65535):")
		.SetDefault(false)
		.SetReadMapping([](const ATPropertySet& props) { return props.GetUint32("port", 0) != 0; });

	auto& port = view.AddIntEdit();
	port.SetDefault(9000).SetRange(1, 65535).SetLabel(L"Listen port").SetTag("port")
		.SetReadMapping([](const ATPropertySet& props) {
			const uint32 value = props.GetUint32("port", 0);
			return value ? (sint32)std::min<uint32>(value, INT32_MAX) : 9000;
		})
		.SetWriteMapping([&accept](ATPropertySet& props, sint32 value) {
			if (accept.GetValue())
				props.SetUint32("port", (uint32)value);
			else
				props.Unset("port");
		});
	port.SetEnableExpr([&accept] { return accept.GetValue(); });

	view.AddCheckbox().SetText(L"Accept IPv&6 connections").SetTag("ipv6").SetDefault(true)
		.SetEnableExpr([&accept] { return accept.GetValue(); });

	if (includeUnthrottled) {
		auto& unthrottled = view.AddCheckbox();
		unthrottled.SetText(L"Disable serial port rate t&hrottling").SetTag("unthrottled").SetDefault(false);
		if (!enableUnthrottled)
			unthrottled.SetEnableExpr([] { return false; });
	}

	if (addExtra)
		addExtra(view);

	view.AddStringEdit().SetLabel(L"Dial proxy address").SetTag("dialaddr").SetDefault(L"");
	view.AddStringEdit().SetLabel(L"Service").SetTag("dialsvc").SetDefault(L"");

	if (includeNetworkMode)
		ATUIAddModemNetworkMode(view);
}

void ATUIBuildConfigDevModem(IATUIConfigView& view) {
	ATUIAddModemCommonSettings(view, true, true, [](IATUIConfigView& extraView) {
		auto& speed = extraView.AddIntDropDown();
		speed.SetLabel(L"Reported connection speed").SetTag("connect_rate").SetDefault(9600);
		for (sint32 rate : kConnectionSpeeds) {
			VDStringW label;
			label.sprintf(L"%d baud", rate);
			speed.AddChoice(rate, label.c_str());
		}
		speed.SetReadMapping([](const ATPropertySet& props) {
			const uint32 rate = props.GetUint32("connect_rate", 9600);
			const auto it = std::lower_bound(std::begin(kConnectionSpeeds), std::end(kConnectionSpeeds), rate);
			if (it == std::end(kConnectionSpeeds)) return kConnectionSpeeds[std::size(kConnectionSpeeds)-1];
			if (it != std::begin(kConnectionSpeeds) && rate - it[-1] < (uint32)(*it - rate)) return it[-1];
			return *it;
		});
		speed.SetWriteMapping([](ATPropertySet& props, sint32 value) { props.SetUint32("connect_rate", (uint32)value); });
		extraView.AddCheckbox().SetText(L"Re&quire DTE baud rate to match connection speed").SetTag("check_rate").SetDefault(false);
	});
}

bool ATUIConfDevModem(VDGUIHandle h, ATPropertySet& props) {
	return ATUIShowDialogGenericConfig(h, props, L"Modem setup", ATUIBuildConfigDevModem);
}
