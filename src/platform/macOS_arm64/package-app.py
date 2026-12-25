#!/usr/bin/env python3
"""Package the native executable with every resource mapped by its AppKit host."""
import argparse
import hashlib
import json
import pathlib
import plistlib
import re
import shutil

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--bundle", type=pathlib.Path, required=True)
parser.add_argument("--firmware", type=pathlib.Path, required=True)
parser.add_argument("--help-directory", type=pathlib.Path, required=True)
args = parser.parse_args()
root = pathlib.Path(__file__).resolve().parents[3]
contents = args.bundle / "Contents"
resources = contents / "Resources"
resources.mkdir(parents=True, exist_ok=True)
executable = contents / "MacOS/Altirra"
if not executable.is_file():
    parser.error(f"Native executable missing: {executable}")

# Keep this list tied to the production resource map, including the disk loader,
# mechanical audio samples and help. Missing data fails the build explicitly.
host = (root / "src/platform/macOS_arm64/Altirra/source/oshelper.mm").read_text()
locations = re.findall(r'ATResourceLocation\s+\w+\s*\{\s*"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\s*\}', host)
if not locations:
    raise RuntimeError("No native resource mappings found")
for directory, name, source in locations:
    source_path = root / source if source.startswith("src/") else args.firmware / name
    target = resources / directory / name
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source_path, target)
shutil.copytree(args.help_directory, resources / "Help", dirs_exist_ok=True)
for license_name in ("Copying", "Copying.RMT"):
    shutil.copy2(root / license_name, resources / license_name)

version_header = root / "src/Altirra/autobuild/version.h"
if not version_header.exists():
    version_header = root / "src/Altirra/autobuild_default/version.h"
version = re.search(r'^#define\s+AT_VERSION\s+"([^"]+)"', version_header.read_text(), re.M).group(1)
plist = {
    "CFBundleName": "Altirra", "CFBundleDisplayName": "Altirra",
    "CFBundleExecutable": "Altirra", "CFBundleIdentifier": "org.maltirra.Altirra",
    "CFBundlePackageType": "APPL", "CFBundleVersion": "1",
    "CFBundleShortVersionString": version if re.fullmatch(r"\d+(?:\.\d+){0,2}", version) else "0.0.0",
    "CFBundleGetInfoString": f"Altirra {version} — macOS ARM64 development build",
    "NSHumanReadableCopyright": "Copyright © Avery Lee and contributors. GPL v2 or later.",
    "NSPrincipalClass": "NSApplication", "NSHighResolutionCapable": True,
    "LSMinimumSystemVersion": "15.0", "LSRequiresNativeExecution": True,
    "CFBundleDocumentTypes": [{
        "CFBundleTypeName": "Atari emulator image", "CFBundleTypeRole": "Viewer",
        "LSHandlerRank": "Alternate",
        "CFBundleTypeExtensions": ["xex", "com", "obx", "atr", "xfd", "atx", "car", "rom", "cas", "atstate"],
    }],
}
with (contents / "Info.plist").open("wb") as stream:
    plistlib.dump(plist, stream)
(contents / "PkgInfo").write_bytes(b"APPL????")
manifest = {p.relative_to(resources).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in sorted(resources.rglob("*")) if p.is_file() and p.name != "resource-manifest.json"}
(resources / "resource-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
print(f"PACKAGED {args.bundle}: {len(locations)} mapped resources, standalone help and licenses")
