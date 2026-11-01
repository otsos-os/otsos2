"""Explicit user-run comparison against independently generated fixtures."""
import json
import pathlib
import subprocess

root = pathlib.Path(__file__).parent
manifest = json.loads((root / "build/fixtures/manifest.json").read_text())
for case in manifest:
    subprocess.run([str(root / "build/pkg_tests"), *case], check=True)
print(f"{len(manifest)} compression fixtures passed")
