#!/usr/bin/env python3
"""Verify a relocated app bundle, then boot BASIC through its real AppKit entry."""
import argparse
import hashlib
import json
import pathlib
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("bundle", type=pathlib.Path)
args = parser.parse_args()
with tempfile.TemporaryDirectory(prefix="altirra-standalone-") as temporary:
    bundle = pathlib.Path(temporary) / "Altirra.app"
    subprocess.run(["ditto", str(args.bundle.resolve()), str(bundle)], check=True)
    resources = bundle / "Contents/Resources"
    manifest = json.loads((resources / "resource-manifest.json").read_text())
    for relative, expected in manifest.items():
        resource = resources / relative
        if hashlib.sha256(resource.read_bytes()).hexdigest() != expected:
            raise RuntimeError(f"Packaged resource differs: {relative}")
    executable = bundle / "Contents/MacOS/Altirra"
    # Neither the current directory nor the executable's parents contain the
    # source tree; ROMs, samples and help must come from the copied bundle.
    result = subprocess.run([str(executable), "--smoke-test"], cwd=temporary,
                            capture_output=True, text=True, timeout=60)
    print(result.stdout, end="")
    print(result.stderr, end="")
    if result.returncode or "APP SMOKE PASSED:" not in result.stdout:
        raise RuntimeError(f"Standalone application failed (exit {result.returncode})")
    print(f"Verified {len(manifest)} packaged resources outside the source tree")
