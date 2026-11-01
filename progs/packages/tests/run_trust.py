"""Verify the program-owned trust path against Debian's cached InRelease."""

import os
import pathlib
import subprocess
import tempfile


ROOT = pathlib.Path(__file__).resolve().parent
PROBE = ROOT / "build/trust-probe"
KEYRING = pathlib.Path(
    "/usr/share/keyrings/debian-archive-keyring.pgp"
)
INRELEASE = pathlib.Path(
    "/var/lib/apt/lists/deb.debian.org_debian_dists_trixie_InRelease"
)


def run(arguments, expected=0):
    environment = os.environ.copy()
    environment.setdefault("ASAN_OPTIONS", "detect_leaks=0")
    result = subprocess.run(
        [str(PROBE), *map(str, arguments)],
        capture_output=True,
        env=environment,
    )
    assert b"runtime error:" not in result.stderr, result.stderr
    assert result.returncode == expected, result.stderr
    return result.stdout


def main():
    if not KEYRING.exists() or not INRELEASE.exists():
        print("Debian trust fixtures unavailable")
        return
    expected = subprocess.run(
        ["gpgv", "--keyring", str(KEYRING), "--output", "-",
         str(INRELEASE)],
        check=True,
        capture_output=True,
    ).stdout
    assert run([KEYRING, INRELEASE, "trixie"]) == expected
    run([KEYRING, INRELEASE, "bookworm"], 1)
    run([ROOT / "missing-keyring", INRELEASE, "trixie"], 1)
    damaged = bytearray(INRELEASE.read_bytes())
    damaged[damaged.index(b"Origin: Debian") + 8] ^= 1
    with tempfile.NamedTemporaryFile() as changed:
        changed.write(damaged)
        changed.flush()
        run([KEYRING, changed.name, "trixie"], 1)
    print("Program trust layer verified Debian InRelease and Release metadata")


if __name__ == "__main__":
    main()
