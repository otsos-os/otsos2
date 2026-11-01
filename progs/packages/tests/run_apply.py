"""Exercise one complete package transaction with a real Debian archive."""

import os
import pathlib
import shutil
import subprocess


ROOT = pathlib.Path(__file__).resolve().parent
BUILD = ROOT / "build/apply-fixtures"
BINARY = ROOT / "build/apply-tests"


def package(version: str, content: str) -> pathlib.Path:
    tree = BUILD / f"tree-{version}"
    control = tree / "DEBIAN/control"
    program = tree / "usr/bin/apply-test"
    manual = tree / "usr/share/man/man3/Locale::gettext.3pm.gz"
    special = tree / "usr/share/doc/apply-test/name %?#\\sample"
    progress = tree / "usr/share/doc/apply-test/progress.bin"
    control.parent.mkdir(parents=True)
    program.parent.mkdir(parents=True)
    manual.parent.mkdir(parents=True)
    special.parent.mkdir(parents=True)
    control.write_text(
        "Package: apply-test\n"
        f"Version: {version}\n"
        "Architecture: amd64\n"
        "Maintainer: otsos tests <test@invalid>\n"
        "Description: transaction test\n"
    )
    program.write_text(content)
    program.chmod(0o755)
    manual.write_text(content)
    special.write_text(content)
    progress.write_bytes((content.encode() * 65536)[:262144])
    (program.parent / "apply-link").symlink_to("apply-test")
    archive = BUILD / f"apply-test_{version}.deb"
    subprocess.run(
        ["dpkg-deb", "--build", "--root-owner-group", tree, archive],
        check=True,
        capture_output=True,
    )
    return archive


def main() -> None:
    shutil.rmtree(BUILD, ignore_errors=True)
    BUILD.mkdir(parents=True)
    root = BUILD / "root"
    state = BUILD / "state"
    root.mkdir()
    state.mkdir()
    one = package("1", "one\n")
    two = package("2", "two\n")
    environment = dict(os.environ, ASAN_OPTIONS="detect_leaks=1")
    result = subprocess.run(
        [BINARY, root, state, one, two],
        capture_output=True,
        env=environment,
    )
    assert b"Sanitizer" not in result.stderr, result.stderr
    assert b"runtime error:" not in result.stderr, result.stderr
    assert result.returncode == 0, (result.stdout, result.stderr)
    assert b"Progress:" in result.stdout, result.stdout
    assert b"Stage:" not in result.stdout, result.stdout
    assert b"apt: stage" not in result.stderr, result.stderr
    previous = None
    for update in result.stdout.split(b"\r"):
        if b"% Unpacking" not in update:
            previous = None
            continue
        current = update.split(b"%", 1)[0][-3:].strip()
        assert current != previous, (current, result.stdout)
        previous = current
    print(result.stdout.decode(), end="")


if __name__ == "__main__":
    main()
