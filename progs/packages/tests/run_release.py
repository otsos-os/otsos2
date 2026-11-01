"""Debian Release oracle; host package state is read only."""

import email.utils
import gzip
import hashlib
import lzma
import pathlib
import subprocess

ROOT = pathlib.Path(__file__).resolve().parent
BINARY = ROOT / "build/release-probe"
FIXTURES = ROOT / "build/release-fixtures"
STAMP = 1772323200  # 2026-03-01 UTC


def run(path, *args, error=None, mode="parse", now=STAMP, suite="trixie"):
    result = subprocess.run([str(BINARY), mode, str(path), suite, str(now),
                             *map(str, args)], capture_output=True)
    assert b"Sanitizer" not in result.stderr, result.stderr
    assert b"runtime error:" not in result.stderr, result.stderr
    assert result.returncode == (0 if error is None else 1), (path, error, result.stderr)
    if error is not None:
        assert result.stderr.strip() == str(error).encode(), result.stderr
    return result.stdout.decode()


def main():
    FIXTURES.mkdir(parents=True, exist_ok=True)
    plain = b"Package: native-test\nVersion: 1\nArchitecture: amd64\n\n"
    indexes = {"main/binary-amd64/Packages": plain,
               "main/binary-amd64/Packages.gz": gzip.compress(plain),
               "main/binary-amd64/Packages.xz": lzma.compress(plain)}
    date = email.utils.formatdate(STAMP - 86400, usegmt=True)
    expiry = email.utils.formatdate(STAMP + 86400, usegmt=True)
    header = ("Origin: Debian\nLabel: Debian\nSuite: stable\nCodename: trixie\n"
              "Components: main contrib\nArchitectures: amd64 arm64\n"
              f"Date: {date}\nValid-Until: {expiry}\nAcquire-By-Hash: yes\n")
    hashes = ""
    for algorithm in ("sha256", "sha512"):
        hashes += algorithm.upper() + ":\n"
        for name, data in indexes.items():
            hashes += f" {hashlib.new(algorithm, data).hexdigest()} {len(data)} {name}\n"
    text = header + hashes
    release = FIXTURES / "Release"
    release.write_text(text)
    rows = run(release).splitlines()
    assert rows[0] == f"3 {STAMP - 86400} {STAMP + 86400} 1"
    assert rows[1] == "main/binary-amd64/Packages.xz"
    expected = [f"{name} {len(data)} {hashlib.sha256(data).hexdigest()} "
                f"{hashlib.sha512(data).hexdigest()}" for name, data in indexes.items()]
    assert rows[2:] == expected
    security_text = text.replace(
        "Components: main contrib",
        "Components: updates/main updates/contrib",
    )
    release.write_text(security_text)
    security_rows = run(release).splitlines()
    assert security_rows[1] == "main/binary-amd64/Packages.xz"
    release.write_text(text)
    run(release, mode="alloc")
    run(release, error=-6, suite="bookworm")
    run(release, error=-6, now=STAMP - 86401)
    run(release, error=-6, now=STAMP + 86400)
    for name, data in indexes.items():
        payload = FIXTURES / name.rsplit("/", 1)[1]
        payload.write_bytes(data)
        run(release, name, payload)
        payload.write_bytes(bytes([data[0] ^ 1]) + data[1:])
        run(release, name, payload, error=-6)
        payload.write_bytes(data[:-1])
        run(release, name, payload, error=-6)
    cases = [
        (text + "Suite: malicious\n", -3),
        (text + "\nPackage: other\n", -3),
        (text.replace("Acquire-By-Hash: yes", "Acquire-By-Hash: maybe"), -3),
        (text.replace(date, "Sat, 29 Feb 2026 00:00:00 GMT"), -3),
        (text.replace(date, "Fri, 28 Feb 2026 00:00:00 GMT"), -3),
        (text.replace(date, "Sat, 28 Feb 2026 25:00:00 GMT"), -3),
        (text.replace(expiry, date.replace("28 Feb", "27 Feb")), -3),
        (header + "MD5Sum:\n " + "0" * 32 + " 1 main/Packages\n", -3),
        (header + "SHA256:\n " + "g" * 64 + " 1 main/Packages\n", -3),
        (header + "SHA256:\n " + "0" * 64 + "\n 1 main/Packages\n", -3),
        (header + "SHA256:\n " + "0" * 64 + " 18446744073709551616 p\n", -9),
    ]
    for name in ("../Packages", "/Packages", "main//Packages", "main/./Packages",
                 "main/../../Packages", "main/%2e%2e/Packages", "main/Packages?x",
                 "https://mirror/Packages", "main\\Packages", "main/Packages/"):
        cases.append((header + "SHA256:\n " + "0" * 64 + f" 1 {name}\n", -3))
    entry = " " + "0" * 64 + " 1 main/Packages\n"
    cases.append((header + "SHA256:\n" + entry + entry, -3))
    cases.append((header + "SHA256:\n" + entry + "SHA512:\n " + "0" * 128 +
                  " 2 main/Packages\n", -3))
    for i, (contents, error) in enumerate(cases):
        path = FIXTURES / f"bad-{i}"
        path.write_text(contents)
        run(path, error=error)
    release.write_bytes(text.replace("\n", "\r\n").encode())
    assert run(release).splitlines() == rows
    # Check real local metadata against Python's independent digest parser.
    source = pathlib.Path("/var/lib/apt/lists/deb.debian.org_debian_dists_trixie_InRelease")
    actual = 0
    if source.exists():
        cleartext = source.read_text().split("\n\n", 1)[1].split(
            "-----BEGIN PGP SIGNATURE-----", 1)[0]
        cleartext = "\n".join(line[2:] if line.startswith("- ") else line
                              for line in cleartext.splitlines()) + "\n"
        release.write_text(cleartext)
        lines = cleartext.splitlines()
        timestamps = {line.split(": ", 1)[0]: email.utils.parsedate_to_datetime(
            line.split(": ", 1)[1]).timestamp() for line in lines
            if line.startswith(("Date: ", "Valid-Until: "))}
        current = int(timestamps["Date"])
        result = run(release, now=current).splitlines()
        checksums = {}
        algorithm = None
        for line in lines:
            if not line.startswith(" "):
                algorithm = line[:-1] if line in ("SHA256:", "SHA512:") else None
            elif algorithm:
                digest, size, name = line.split()
                row = checksums.setdefault(name, [int(size), "0" * 64, "0" * 128])
                assert row[0] == int(size)
                row[1 if algorithm == "SHA256" else 2] = digest
        observed = {parts[0]: [int(parts[1]), *parts[2:]]
                    for parts in map(str.split, result[2:])}
        assert observed == checksums
        actual = len(checksums)
        payload = source.with_name("deb.debian.org_debian_dists_trixie_main_binary-amd64_Packages")
        if payload.exists():
            run(release, "main/binary-amd64/Packages", payload, now=current)
    print(f"Release: {len(cases)} malformed cases, checksums/expiry/allocation failures passed; "
          f"{actual} real Debian indexes matched")


if __name__ == "__main__":
    main()
