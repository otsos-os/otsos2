"""Host interoperability oracle: build packages, never install or run scripts."""

import hashlib
import io
import json
import math
import os
import pathlib
import random
import subprocess
import tarfile


ROOT = pathlib.Path(__file__).resolve().parent
FIXTURES = ROOT / "build" / "deb-fixtures"
BINARY = ROOT / "build" / "deb_tests"
EPOCH = 1700000000
ENVIRONMENT = {**os.environ, "SOURCE_DATE_EPOCH": str(EPOCH)}
CONTROL = (
    "Package: libpkg-fixture\n"
    "Version: 2:1.0~rc3+native-7\n"
    "Architecture: amd64\n"
    "Maintainer: OTSOS tests <tests@example.invalid>\n"
    "Section: devel\n"
    "Priority: optional\n"
    "Installed-Size: 1024\n"
    "Depends: dependency-a (>= 1.2~rc1) | dependency-b, libc6:any\n"
    "Pre-Depends: bootstrap (>= 2:1.0-1)\n"
    "Provides: virtual-fixture (= 2:1.0~rc3+native-7)\n"
    "Recommends: fixture-doc\n"
    "Conflicts: old-fixture (<< 1.0)\n"
    "Multi-Arch: foreign\n"
    "Description: Native Debian archive fixture\n"
    " Long description with UTF-8: Проверка архива.\n"
    " .\n"
    " Second paragraph with folded fields.\n"
).encode()


def execute(arguments):
    result = subprocess.run(
        [str(arg) for arg in arguments], env=ENVIRONMENT,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False,
    )
    if result.returncode:
        raise AssertionError(
            f"{arguments}: exit {result.returncode}\n"
            f"{result.stderr.decode(errors='replace')}"
        )
    return result.stdout


def reject(mode, package, error=None):
    result = subprocess.run(
        [str(BINARY), mode, str(package)], env=ENVIRONMENT,
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, check=False,
    )
    assert result.returncode == 1, (package, result.returncode, result.stderr)
    assert b"Sanitizer" not in result.stderr, (package, result.stderr)
    assert b"runtime error:" not in result.stderr, (package, result.stderr)
    if error is not None:
        assert f"({error})".encode() in result.stderr, (package, result.stderr)


def write_file(tree, name, data, mode=0o644):
    target = tree / name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    target.chmod(mode)
    return target


def create_tree():
    # Repeated invocation uses the same deterministic, isolated tree.
    tree = FIXTURES / "tree"
    rng = random.Random(20102026)
    write_file(tree, "DEBIAN/control", CONTROL)
    write_file(tree, "DEBIAN/conffiles", b"/etc/libpkg-fixture.conf\n")
    write_file(tree, "DEBIAN/postinst", b"#!/bin/sh\nexit 0\n", 0o755)
    write_file(tree, "etc/libpkg-fixture.conf", b"enabled=true\n", 0o640)
    write_file(tree, "usr/bin/libpkg-fixture", b"fixture executable\n", 0o755)
    write_file(tree, "usr/share/libpkg-fixture/empty", b"")
    write_file(tree, "usr/share/libpkg-fixture/binary", bytes(range(256)) * 16)
    write_file(tree, "usr/share/libpkg-fixture/random", rng.randbytes(256 * 1024))
    write_file(tree, "usr/share/libpkg-fixture/repeated", b"native package\n" * 50000)
    write_file(tree, "usr/share/libpkg-fixture/space and \"quote\"", b"spaces\n")
    write_file(tree, "usr/share/libpkg-fixture/данные", "Привет\n".encode())
    write_file(tree, "usr/share/libpkg-fixture/" + "long" * 40, b"long name\n")
    long_path = "usr/share/libpkg-fixture/" + ("nested-" + "a" * 50 + "/") * 6
    write_file(tree, long_path + "leaf", b"long path\n")
    links = tree / "usr/share/libpkg-fixture"
    symlink = links / "symlink"
    if not symlink.is_symlink():
        symlink.symlink_to("../../../etc/libpkg-fixture.conf")
    hardlink = links / "hardlink"
    if not hardlink.exists():
        os.link(links / "binary", hardlink)
    long_link = links / "long-symlink"
    if not long_link.is_symlink():
        long_link.symlink_to(long_path + "leaf")
    for directory, dirs, files in os.walk(tree):
        for name in [*dirs, *files]:
            os.utime(pathlib.Path(directory) / name, (EPOCH, EPOCH),
                     follow_symlinks=False)
        os.utime(directory, (EPOCH, EPOCH))
    return tree


def reference_entries(data):
    rows = []
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:") as archive:
        for entry in archive:
            # Hard links have no body; extractfile would resolve their target.
            content = archive.extractfile(entry).read() if entry.isreg() else b""
            rows.append({
                "path": entry.name.rstrip("/") if entry.isdir() else entry.name,
                "link": entry.linkname,
                "type": entry.type[0],
                "mode": entry.mode,
                "uid": entry.uid,
                "gid": entry.gid,
                "size": entry.size,
                "mtime": math.floor(entry.mtime),
                "mtime_nsec": int((entry.mtime - math.floor(entry.mtime)) * 10**9),
                "device_major": entry.devmajor,
                "device_minor": entry.devminor,
                "sha256": hashlib.sha256(content).hexdigest(),
            })
    return rows


def check_rows(output, reference):
    rows = [json.loads(line) for line in output.splitlines()]
    for row in rows:
        if row["type"] == ord("5"):
            row["path"] = row["path"].rstrip("/")
    assert rows == reference_entries(reference), "tar metadata differs"
    return len(rows)


def tar_tests():
    count = 0
    for name, form in (("ustar", tarfile.USTAR_FORMAT),
                       ("gnu", tarfile.GNU_FORMAT), ("pax", tarfile.PAX_FORMAT)):
        output = io.BytesIO()
        global_pax = {"comment": "c" * (1024 * 1024 + 1), "uid": "42"}
        with tarfile.open(fileobj=output, mode="w", format=form,
                          pax_headers=global_pax if name == "pax" else {}) as archive:
            path = "path/" + "long" * (48 if name != "ustar" else 12)
            entry = tarfile.TarInfo(path)
            entry.size = 1100
            entry.mode = 0o751
            entry.uid = 3000000 if name != "ustar" else 42
            entry.gid = 4294960000 if name != "ustar" else 70
            entry.mtime = -123.125 if name == "pax" else -42 if name == "gnu" else EPOCH
            archive.addfile(entry, io.BytesIO(bytes(range(100)) * 11))
            link = tarfile.TarInfo("hardlink")
            link.type = tarfile.LNKTYPE
            link.linkname = path
            archive.addfile(link)
            symlink = tarfile.TarInfo("symlink")
            symlink.type = tarfile.SYMTYPE
            symlink.linkname = path
            archive.addfile(symlink)
            device = tarfile.TarInfo("device")
            device.type = tarfile.CHRTYPE
            device.devmajor = 1
            device.devminor = 3
            archive.addfile(device)
            directory = tarfile.TarInfo("directory/")
            directory.type = tarfile.DIRTYPE
            archive.addfile(directory)
            fifo = tarfile.TarInfo("fifo")
            fifo.type = tarfile.FIFOTYPE
            archive.addfile(fifo)
        data = output.getvalue()
        target = FIXTURES / f"{name}.tar"
        target.write_bytes(data)
        for fragment in (1, 16, 511, 4096):
            check_rows(execute([BINARY, f"raw-tar-{fragment}", target]), data)
            count += 1
        for suffix, damaged in (
                ("checksum", bytes([data[0] ^ 1]) + data[1:]),
                ("header", data[:511]), ("trailer", data + b"x"),
                ("unaligned", data + b"\0")):
            target = FIXTURES / f"{name}-{suffix}.tar"
            target.write_bytes(damaged)
            reject("raw-tar-511", target)
            count += 1
    print(f"{count} tar streaming/metadata/corruption cases passed", flush=True)


def members(data):
    assert data[:8] == b"!<arch>\n"
    offset = 8
    entries = []
    while offset < len(data):
        header = data[offset:offset + 60]
        assert len(header) == 60 and header[-2:] == b"`\n"
        size = int(header[48:58])
        entries.append((header[:16].rstrip(b" /"), offset, offset + 60, size))
        offset += 60 + size + (size & 1)
    assert offset == len(data)
    return entries


def corrupted_tests(package):
    data = package.read_bytes()
    entries = members(data)
    control = entries[1]
    payload = entries[2]
    cases = [
        ("bad-magic", "info", 0, ord("?")),
        ("bad-header", "info", control[1] + 58, ord("?")),
        ("bad-version", "info", entries[0][2], ord("3")),
        ("control-check", "info", control[2] + control[3] - 9, None),
        ("data-check", "data", payload[2] + payload[3] - 9, None),
    ]
    for name, mode, offset, value in cases:
        damaged = bytearray(data)
        damaged[offset] = damaged[offset] ^ 0x80 if value is None else value
        target = FIXTURES / f"{name}.deb"
        target.write_bytes(damaged)
        reject(mode, target)
    for size in (0, 7, 9, control[2] + 3, payload[2] + payload[3] - 1):
        target = FIXTURES / f"truncated-{size}.deb"
        target.write_bytes(data[:size])
        reject("info", target)
    return len(cases) + 5


def main():
    FIXTURES.mkdir(parents=True, exist_ok=True)
    print(execute(["dpkg-deb", "--version"]).decode().splitlines()[0], flush=True)
    tree = create_tree()
    variants = (
        ("none", "none", 0, []),
        ("gzip-1", "gzip", 1, []),
        ("gzip-9", "gzip", 9, []),
        ("xz-0", "xz", 0, []),
        ("xz-6", "xz", 6, []),
        ("xz-9", "xz", 9, []),
        ("mixed", "xz", 6, ["--no-uniform-compression"]),
    )
    for name, compression, level, extra in variants:
        package = FIXTURES / f"{name}.deb"
        execute(["dpkg-deb", "--root-owner-group", "--threads-max=1",
                 f"-Z{compression}", f"-z{level}", *extra,
                 "--build", tree, package])
        control = execute([BINARY, "info", package])
        assert execute([BINARY, "info-short", package]) == control
        assert control == CONTROL, name
        assert control == execute(["dpkg-deb", "--field", package]), name
        data = execute([BINARY, "data", package])
        reference = execute(["dpkg-deb", "--fsys-tarfile", package])
        assert data == reference, f"{name}: decompressed tar differs"
        assert execute([BINARY, "data-short", package]) == reference
        entries = check_rows(execute([BINARY, "tar", package]), reference)
        check_rows(execute([BINARY, "tar-pull", package]), reference)
        execute([BINARY, "alloc-info", package])
        execute([BINARY, "alloc-data", package])
        reject("stop", package, -6)
        reject("io-info", package, -4)
        reject("io-data", package, -4)
        print(f"{name}: control, data tar, {entries} entries passed", flush=True)

    count = corrupted_tests(FIXTURES / "xz-6.deb")
    large_tree = FIXTURES / "large-tree"
    large_control = CONTROL + b"X-Large-Field: " + b"a" * (1024 * 1024 + 1) + b"\n"
    write_file(large_tree, "DEBIAN/control", large_control)
    write_file(large_tree, "DEBIAN/extra", b"b" * (17 * 1024 * 1024))
    write_file(large_tree, "usr/share/large-fixture", b"large control fixture\n")
    large_package = FIXTURES / "large.deb"
    execute(["dpkg-deb", "--root-owner-group", "--threads-max=1", "-Zgzip",
             "--build", large_tree, large_package])
    assert execute([BINARY, "info", large_package]) == large_control
    assert execute([BINARY, "data", large_package]) == execute(
        ["dpkg-deb", "--fsys-tarfile", large_package])
    print("Control text >1 MiB and control archive >16 MiB passed", flush=True)
    tar_tests()
    package = FIXTURES / "zstd.deb"
    execute(["dpkg-deb", "--root-owner-group", "--threads-max=1", "-Zzstd",
             "--build", tree, package])
    reject("info", package, -5)
    reject("data", package, -5)
    print(f"{len(variants) + 1} real .deb variants and {count} damaged archives passed; "
          "zstd correctly reports unsupported", flush=True)


if __name__ == "__main__":
    main()
