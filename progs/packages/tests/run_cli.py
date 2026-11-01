"""Host tests of the production frontend; packages are never installed."""

import io
import os
import pathlib
import subprocess
import tarfile


ROOT = pathlib.Path(__file__).resolve().parents[3]
FIXTURES = ROOT / "libc/LibPkg/tests/build/deb-fixtures"
BINARY = pathlib.Path(__file__).resolve().parent / "build/dpkg-deb"


def execute(binary, arguments, expected=0, output=subprocess.PIPE):
    result = subprocess.run(
        [str(binary), *map(str, arguments)], stdout=output,
        stderr=subprocess.PIPE, check=False,
    )
    assert result.returncode == expected, (arguments, result.returncode,
                                           result.stderr.decode())
    assert b"Sanitizer" not in result.stderr, result.stderr
    assert b"runtime error:" not in result.stderr, result.stderr
    return result.stdout


def permissions(entry):
    text = list("rwxrwxrwx")
    for i in range(9):
        if not entry.mode & (1 << (8 - i)):
            text[i] = "-"
    for bit, execute_bit, index, on, off in (
        (0o4000, 0o100, 2, "s", "S"),
        (0o2000, 0o010, 5, "s", "S"),
        (0o1000, 0o001, 8, "t", "T"),
    ):
        if entry.mode & bit:
            text[index] = on if entry.mode & execute_bit else off
    kind = {b"5": "d", b"2": "l", b"3": "c", b"4": "b",
            b"6": "p", b"1": "h"}.get(entry.type, "-")
    return kind + "".join(text)


def contents(data):
    rows = []
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        for entry in archive:
            # The frontend prints the original directory slash from the tar.
            path = entry.name + "/" if entry.isdir() else entry.name
            line = (f"{permissions(entry)} {entry.uid}/{entry.gid} "
                    f"{entry.size} {int(entry.mtime)} {path}")
            if entry.issym():
                line += f" -> {entry.linkname}"
            elif entry.islnk():
                line += f" link to {entry.linkname}"
            rows.append(line)
    return ("\n".join(rows) + "\n").encode()


def main():
    count = 0
    for name in ("none", "gzip-1", "gzip-9", "xz-0", "xz-6", "xz-9",
                 "mixed", "large"):
        package = FIXTURES / f"{name}.deb"
        for fields in ([], ["Package"], ["package"], ["Version"],
                       ["Description"], ["Missing"],
                       ["Package", "Missing", "Description"]):
            args = ["--field", package, *fields]
            assert execute(BINARY, args) == execute("dpkg-deb", args), args
            count += 1
        for action in ("--ctrl-tarfile", "--fsys-tarfile"):
            args = [action, package]
            assert execute(BINARY, args) == execute("dpkg-deb", args), args
            count += 1
        data = execute("dpkg-deb", ["--fsys-tarfile", package])
        assert execute(BINARY, ["--contents", package]) == contents(data)
        count += 1
    package = FIXTURES / "xz-6.deb"
    for short, long in (("-f", "--field"), ("-c", "--contents")):
        assert execute(BINARY, [short, package]) == execute(
            BINARY, [long, package])
        count += 1
    for args in ([], ["--unknown", package], ["-c", package, "extra"],
                 ["-f"]):
        execute(BINARY, args, 2)
        count += 1
    execute(BINARY, ["--help"])
    execute(BINARY, ["--field", FIXTURES / "absent.deb"], 1)
    execute(BINARY, ["--field", FIXTURES / "bad-magic.deb"], 1)
    execute(BINARY, ["--field", FIXTURES / "control-check.deb"], 1)
    execute(BINARY, ["--fsys-tarfile", FIXTURES / "data-check.deb"], 1)
    execute(BINARY, ["--field", FIXTURES / "zstd.deb"], 1)
    for action in ("--field", "--contents", "--fsys-tarfile"):
        with open(os.devnull if not pathlib.Path("/dev/full").exists()
                  else "/dev/full", "wb", buffering=0) as stream:
            if stream.name == "/dev/full":
                execute(BINARY, [action, package], 1, stream)
                count += 1
    print(f"{count + 6} frontend comparisons and error cases passed")


if __name__ == "__main__":
    main()
