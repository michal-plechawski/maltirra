#!/usr/bin/env python3
"""Check that Altirra's portable UI command catalog matches Windows registrations."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
WINDOWS_SOURCE = ROOT / "src/platform/Windows_x64/Altirra/source"
SHARED_SOURCE = ROOT / "src/Altirra/source/uicommandcatalog.cpp"

TABLES = {
	"cmds.cpp": ("kATCommands", {"VideoDeinterlaceCommand"}),
	"cmdaudio.cpp": ("kATCommandsAudio", set()),
	"cmdinput.cpp": ("kATCommandsInput", set()),
	"cmdview.cpp": ("kATCommandsView", set()),
	"cmddebug.cpp": ("kATCommandsDebug", {"MakeSymbolLoadCommand", "MakeScriptLoadCommand"}),
	"cmdcassette.cpp": ("kATCommandsCassette", set()),
	"cmdoptions.cpp": ("kCommands", {"ATMakeOnCommandOptionToggle", "ATMakeOnCommandOptionRadio"}),
	"cmdsystem.cpp": ("kCommands", set()),
}

INITIALIZERS = {
	"ATUIInitCommandMappingsAudio",
	"ATUIInitCommandMappingsInput",
	"ATUIInitCommandMappingsView",
	"ATUIInitCommandMappingsDebug",
	"ATUIInitCommandMappingsCassette",
	"ATUIInitCommandMappingsOption",
	"ATUIInitCommandMappingsSystem",
}


def strip_comments(text: str) -> str:
	"""Replace C++ comments with spaces while preserving string literals."""
	result: list[str] = []
	i = 0
	while i < len(text):
		if text.startswith("//", i):
			end = text.find("\n", i)
			if end < 0:
				result.extend(" " * (len(text) - i))
				break
			result.extend(" " * (end - i))
			i = end
		elif text.startswith("/*", i):
			end = text.find("*/", i + 2)
			if end < 0:
				raise ValueError("unterminated C++ comment")
			result.extend(" " * (end + 2 - i))
			i = end + 2
		elif text[i] == '"':
			start = i
			result.append(text[i])
			i += 1
			while i < len(text):
				result.append(text[i])
				if text[i] == "\\" and i + 1 < len(text):
					i += 1
					result.append(text[i])
				elif text[i] == '"':
					i += 1
					break
				i += 1
			if i >= len(text) and text[-1] != '"':
				raise ValueError(f"unterminated string at offset {start}")
		else:
			result.append(text[i])
			i += 1
	return "".join(result)


def matching_brace(text: str, open_pos: int) -> int:
	depth = 0
	in_string = False
	escaped = False
	for i in range(open_pos, len(text)):
		ch = text[i]
		if in_string:
			if escaped:
				escaped = False
			elif ch == "\\":
				escaped = True
			elif ch == '"':
				in_string = False
		elif ch == '"':
			in_string = True
		elif ch == "{":
			depth += 1
		elif ch == "}":
			depth -= 1
			if depth == 0:
				return i
	raise ValueError("unterminated command table initializer")


def split_entries(body: str) -> list[str]:
	entries: list[str] = []
	start = 0
	brace = paren = bracket = angle = 0
	in_string = escaped = False
	for i, ch in enumerate(body):
		if in_string:
			if escaped:
				escaped = False
			elif ch == "\\":
				escaped = True
			elif ch == '"':
				in_string = False
			continue
		if ch == '"':
			in_string = True
		elif ch == "{":
			brace += 1
		elif ch == "}":
			brace -= 1
		elif ch == "(":
			paren += 1
		elif ch == ")":
			paren -= 1
		elif ch == "[":
			bracket += 1
		elif ch == "]":
			bracket -= 1
		elif ch == "<" and (brace or paren or bracket or re.search(r"[A-Za-z0-9_>]\s*$", body[start:i])):
			angle += 1
		elif ch == ">" and angle:
			angle -= 1
		elif ch == "," and not (brace or paren or bracket or angle):
			entry = body[start:i].strip()
			if entry:
				entries.append(entry)
			start = i + 1
	last = body[start:].strip()
	if last:
		entries.append(last)
	return entries


def table_names(path: Path, table_name: str, known_factories: set[str]) -> list[str]:
	text = strip_comments(path.read_text(encoding="utf-8"))
	declaration = re.search(rf"\bATUICommand\s+{re.escape(table_name)}\s*\[\s*\]\s*=\s*\{{", text)
	if not declaration:
		raise ValueError(f"could not find ATUICommand table {table_name} in {path.name}")
	open_pos = declaration.end() - 1
	end_pos = matching_brace(text, open_pos)
	body = text[open_pos + 1:end_pos]
	entries = split_entries(body)
	names: list[str] = []
	for index, entry in enumerate(entries, 1):
		entry = entry.strip()
		literal = re.match(r'^\{\s*"([^"\\]*)"', entry)
		if literal:
			names.append(literal.group(1))
			continue
		factory = re.match(r"^([A-Za-z_]\w*)\s*(?:<.*>)?\s*\(\s*\"([^\"\\]*)\"", entry, re.S)
		if factory and factory.group(1) in known_factories:
			names.append(factory.group(2))
			continue
		raise ValueError(f"unhandled registration in {path.name}:{table_name} entry {index}: {entry[:120]!r}")
	return names


def source_names() -> list[str]:
	all_names: list[str] = []
	for filename, (table_name, factories) in TABLES.items():
		path = WINDOWS_SOURCE / filename
		text = strip_comments(path.read_text(encoding="utf-8"))
		if not re.search(rf"RegisterCommands\s*\(\s*{re.escape(table_name)}\s*,", text):
			raise ValueError(f"{filename}: table {table_name} has no matching RegisterCommands call")
		all_names.extend(table_names(path, table_name, factories))

	root_text = strip_comments((WINDOWS_SOURCE / "cmds.cpp").read_text(encoding="utf-8"))
	root_init = re.search(r"void\s+ATUIInitCommandMappings\s*\([^)]*\)\s*\{(.*?)\n\}", root_text, re.S)
	if not root_init:
		raise ValueError("could not find top-level ATUIInitCommandMappings body")
	called = set(re.findall(r"\b(ATUIInitCommandMappings\w+)\s*\(", root_init.group(1)))
	if called != INITIALIZERS:
		raise ValueError(f"top-level registration calls differ: missing={sorted(INITIALIZERS - called)}, extra={sorted(called - INITIALIZERS)}")

	folded = [name.casefold() for name in all_names]
	duplicates = sorted({name for name in folded if folded.count(name) > 1})
	if duplicates:
		raise ValueError(f"Windows registers case-insensitive duplicate command names: {duplicates}")
	return sorted(all_names, key=str.casefold)


def shared_names() -> list[str]:
	text = strip_comments(SHARED_SOURCE.read_text(encoding="utf-8"))
	declaration = re.search(r"kUICommandNames\s*\[\s*\]\s*=\s*\{(.*?)\};", text, re.S)
	if not declaration:
		raise ValueError("could not find shared kUICommandNames array")
	return re.findall(r'"([^"\\]*)"', declaration.group(1))


def main() -> int:
	parser = argparse.ArgumentParser(description=__doc__)
	parser.add_argument("--print-names", action="store_true", help="print extracted Windows registrations, one C++ string per line")
	args = parser.parse_args()
	try:
		registered = source_names()
		if args.print_names:
			for name in registered:
				print(f'\t"{name}",')
			return 0
		catalog = shared_names()
		if catalog != sorted(catalog, key=str.casefold):
			raise ValueError("shared command catalog is not sorted case-insensitively")
		if len({name.casefold() for name in catalog}) != len(catalog):
			raise ValueError("shared command catalog contains case-insensitive duplicates")
		if catalog != registered:
			missing = [name for name in registered if name not in catalog]
			extra = [name for name in catalog if name not in registered]
			raise ValueError(f"catalog differs from Windows registrations: expected {len(registered)}, got {len(catalog)}; missing={missing[:20]}, extra={extra[:20]}")
		print(f"UI command catalog matches {len(registered)} Windows registrations")
		return 0
	except (OSError, ValueError) as error:
		print(f"check-ui-command-catalog: {error}", file=sys.stderr)
		return 1


if __name__ == "__main__":
	sys.exit(main())
