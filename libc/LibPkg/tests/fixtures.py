"""Host reference fixtures only; production code uses no Python or liblzma."""
import gzip
import json
import lzma
import pathlib
import random

root = pathlib.Path(__file__).parent / "build" / "fixtures"
root.mkdir(parents=True, exist_ok=True)
rng = random.Random(184467)
samples = {
    "empty": b"",
    "literal": b"Debian native package metadata\n",
    "repeated": (b"Package: example\nVersion: 1.0~rc1-2\n" * 18000),
    "random": rng.randbytes(128 * 1024),
    "mixed": rng.randbytes(32768) + b"native archive dictionary " * 20000,
}
manifest = []
for name, data in samples.items():
    plain = root / f"{name}.raw"
    plain.write_bytes(data)
    encoded = root / f"{name}.gz"
    encoded.write_bytes(gzip.compress(data, mtime=0))
    manifest.append(["gz", str(encoded), str(plain)])
    for check in (lzma.CHECK_NONE, lzma.CHECK_CRC32,
                  lzma.CHECK_CRC64, lzma.CHECK_SHA256):
        for preset in (0, 6, 9):
            encoded = root / f"{name}-{check}-{preset}.xz"
            encoded.write_bytes(lzma.compress(data, check=check, preset=preset))
            manifest.append(["xz", str(encoded), str(plain)])
(root / "manifest.json").write_text(json.dumps(manifest))
