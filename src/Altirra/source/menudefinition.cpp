// Altirra - Atari 800/800XL/5200 emulator
// Copyright (C) 2009-2012 Avery Lee
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program; if not, write to the Free Software
// Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.

#include <utility>
#include <vd2/system/Error.h>
#include <vd2/system/text.h>
#include "menudefinition.h"

namespace {
bool IsDynamicMenu(const VDStringW& command) {
	return command == L"$mru" || command == L"$port1" || command == L"$port2" ||
		command == L"$port3" || command == L"$port4" || command == L"$firmware_os" ||
		command == L"$firmware_basic" || command == L"$profiles" || command == L"$videooutputs";
}

bool IsPortNoneCommand(const VDStringW& command) {
	return command == L"$port1none" || command == L"$port2none" ||
		command == L"$port3none" || command == L"$port4none";
}

[[noreturn]] void ParseError(uint32 line, const char *message) {
	throw MyError("Error parsing menu on line %u: %s", line, message);
}

bool IsSpace(wchar_t c) {
	return c == L' ' || c == L'\t';
}

void TrimTrailingWhitespace(VDStringW& text) {
	while(!text.empty() && IsSpace(text.back()))
		text.pop_back();
}
}

ATMenuDefinition ATParseMenuDefinition(const wchar_t *text, size_t length) {
	if (!text && length)
		throw MyError("Cannot parse a null menu definition.");
	if (!text)
		text = L"";

	ATMenuDefinition result;
	size_t pos = 0;
	uint32 line = 0;
	uint32 maxDepth = 0;

	if (length && text[0] == 0xFEFF)
		++pos;

	while(pos < length) {
		const size_t lineStart = pos;
		while(pos < length && text[pos] != L'\r' && text[pos] != L'\n')
			++pos;
		const size_t lineEnd = pos;

		if (pos < length) {
			const wchar_t newline = text[pos++];
			if (pos < length && (text[pos] == L'\r' || text[pos] == L'\n') && text[pos] != newline)
				++pos;
		}

		++line;
		size_t begin = lineStart;
		uint32 depth = 0;
		while(begin < lineEnd && text[begin] == L'\t') {
			++depth;
			++begin;
		}

		// Leading spaces are ignored by the original resource format.
		while(begin < lineEnd && text[begin] == L' ')
			++begin;

		if (begin == lineEnd)
			continue;

		// Check the limit before using depth to index any platform menu levels.
		if (depth > 15)
			ParseError(line, "indentation level limit exceeded.");
		if (depth > maxDepth)
			throw MyError("Error parsing menu on line %u: indent level %u not yet opened.", line, depth);

		ATMenuDefinitionItem item;
		item.mDepth = depth;
		item.mLine = line;

		if (text[begin] == L'-') {
			for(size_t i = begin; i < lineEnd; ++i) {
				if (text[i] != L'-' && !IsSpace(text[i]))
					ParseError(line, "invalid separator.");
			}
			item.mKind = ATMenuDefinitionKind::Separator;
			result.push_back(std::move(item));
			maxDepth = depth;
			continue;
		}

		VDStringW command;
		bool hasCommand = false;
		for(size_t i = begin; i < lineEnd;) {
			const wchar_t c = text[i];
			if (c == L'{' && i + 1 < lineEnd && text[i + 1] == L'{') {
				item.mText.push_back(L'{');
				i += 2;
			} else if (c == L'}' && i + 1 < lineEnd && text[i + 1] == L'}') {
				item.mText.push_back(L'}');
				i += 2;
			} else if (c == L'{') {
				hasCommand = true;
				++i;
				while(i < lineEnd && IsSpace(text[i]))
					++i;

				const size_t commandStart = i;
				while(i < lineEnd && text[i] != L'}') {
					if (text[i] == L'{')
						ParseError(line, "nested or unescaped opening brace in command.");
					++i;
				}
				if (i == lineEnd)
					ParseError(line, "missing closing brace for command.");

				size_t commandEnd = i;
				while(commandEnd > commandStart && IsSpace(text[commandEnd - 1]))
					--commandEnd;
				if (commandEnd == commandStart)
					ParseError(line, "empty command binding.");

				command.assign(text + commandStart, text + commandEnd);
				++i;
				while(i < lineEnd && IsSpace(text[i]))
					++i;
				if (i != lineEnd)
					ParseError(line, "unexpected text after command binding.");
			} else if (c == L'}') {
				ParseError(line, "unmatched closing brace.");
			} else {
				item.mText.push_back(c);
				++i;
			}
		}

		TrimTrailingWhitespace(item.mText);
		if (!hasCommand) {
			if (item.mText.empty())
				ParseError(line, "menu item has no text or command.");
			item.mKind = ATMenuDefinitionKind::Popup;
		} else if (IsDynamicMenu(command)) {
			item.mCommand = VDTextWToU8(command);
			if (item.mText.empty()) {
				item.mKind = ATMenuDefinitionKind::InlineDynamic;
			} else {
				item.mKind = ATMenuDefinitionKind::Popup;
			}
		} else if (IsPortNoneCommand(command)) {
			if (item.mText.empty())
				ParseError(line, "special port command requires a label.");
			item.mKind = ATMenuDefinitionKind::Command;
			item.mCommand = VDTextWToU8(command);
		} else {
			if (command[0] == L'$')
				throw MyError("Error parsing menu on line %u: unknown special menu '%s'.", line, VDTextWToU8(command).c_str());
			if (item.mText.empty())
				ParseError(line, "only special items can be inline.");
			item.mKind = ATMenuDefinitionKind::Command;
			item.mCommand = VDTextWToU8(command);
		}

		result.push_back(std::move(item));
		maxDepth = item.mKind == ATMenuDefinitionKind::Popup ? depth + 1 : depth;
	}

	return result;
}

VDStringW ATStripMenuMnemonics(const wchar_t *text) {
	VDStringW result;
	if (!text)
		return result;

	for(size_t i = 0; text[i]; ++i) {
		if (text[i] == L'&') {
			if (text[i + 1] == L'&') {
				result.push_back(L'&');
				++i;
			}
		} else
			result.push_back(text[i]);
	}

	return result;
}
