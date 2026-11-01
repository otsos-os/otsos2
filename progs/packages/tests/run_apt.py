"""Exercise apt list/search/show through the production registry consumer."""

import os
import pathlib
import subprocess


ROOT = pathlib.Path(__file__).resolve().parent
BINARY = ROOT / "build/apt"
FIXTURES = ROOT / "build/apt-fixtures"


def run(arguments, environment, expected=0, stdin=None):
    environment = dict(environment)
    environment.setdefault("ASAN_OPTIONS", "detect_leaks=1")
    result = subprocess.run([str(BINARY), *arguments], capture_output=True,
                            env=environment, input=stdin)
    assert b"Sanitizer" not in result.stderr, result.stderr
    assert b"runtime error:" not in result.stderr, result.stderr
    assert result.returncode == expected, (arguments, result.stderr)
    return result.stdout


def main():
    packages = (
        "Package: alpha\nVersion: 2.0\nArchitecture: amd64\n"
        "Installed-Size: 8\nSize: 1024\n"
        "Description: Native alpha tool\n\n"
        "Package: alpha\nVersion: 1.0\nArchitecture: amd64\n"
        "Installed-Size: 4\nSize: 512\n"
        "Description: Old alpha\n\n"
        "Package: beta\nVersion: 1.0\nArchitecture: amd64\n"
        "Depends: docs\nInstalled-Size: 16\nSize: 2048\n"
        "Description: Native beta utility\n long description\n\n"
        "Package: docs\nVersion: 3\nArchitecture: all\n"
        "Installed-Size: 4\nSize: 1024\n"
        "Description: Shared manuals\n\n"
    )
    lists = FIXTURES / "lists"
    index = lists / "test/main/binary-amd64/Packages"
    index.parent.mkdir(parents=True, exist_ok=True)
    index.write_text(packages)
    state = FIXTURES / "state"
    state.mkdir(parents=True, exist_ok=True)
    (state / "status").write_text(
        "Package: alpha\nVersion: 1.0\nArchitecture: amd64\n"
        "Installed-Size: 4\nSize: 512\n"
        "Status: install ok installed\nDescription: Installed alpha\n\n")
    environment = dict(os.environ, PM_TEST_LISTS=str(lists),
                       PM_TEST_STATE=str(state))
    assert run(["list"], environment) == (
        b"alpha 2.0 amd64\nbeta 1.0 amd64\ndocs 3 all\n")
    assert run(["list", "a*"], environment) == b"alpha 2.0 amd64\n"
    assert run(["list", "?eta"], environment) == b"beta 1.0 amd64\n"
    assert run(["search", "native", "tool"], environment) == (
        b"alpha - Native alpha tool\n")
    assert run(["search", "UTILITY"], environment) == (
        b"beta - Native beta utility\n")
    shown = run(["show", "alpha"], environment).decode()
    assert "Package: alpha\nVersion: 2.0\n" in shown
    assert "Version: 1.0" not in shown
    assert "Architecture: all" in run(["show", "docs"], environment).decode()
    install = run(["install", "-s", "beta"], environment)
    assert b"beta (1.0)" in install and b"docs (3)" in install
    assert b"Need to get 3.0 KiB of archives." in install
    assert b"20.0 KiB of additional disk space" in install
    forced = run(["install", "beta", "--force-overwrite", "-s"],
                 environment)
    assert b"beta (1.0)" in forced and b"docs (3)" in forced
    remove = run(["remove", "--simulate", "alpha"], environment)
    assert b"packages will be REMOVED" in remove and b"alpha (1.0)" in remove
    upgrade = run(["upgrade", "-s"], environment)
    assert b"packages will be upgraded" in upgrade and b"alpha (2.0)" in upgrade
    cancelled = run(["install", "beta"], environment, stdin=b"n\n")
    assert b"Do you want to continue? [Y/n]" in cancelled
    assert cancelled.endswith(b"Abort.\n")
    run(["install", "beta"], environment, 1, b"y\n")
    automatic = run(["install", "-y", "beta"], environment, 1)
    assert b"Do you want to continue?" not in automatic
    run(["show", "missing"], environment, 1)
    run(["search"], environment, 1)
    run(["unknown"], environment, 2)
    help_text = run(["--help"], environment)
    assert b"moo [moo [moo]]" in help_text
    assert b"/------\\/" in run(["moo"], environment)
    assert b"_______~(..)~" in run(["moo", "moo"], environment)
    assert b"m00h  (__)" in run(["moo", "moo", "moo"], environment)
    run(["moo", "not-moo"], environment, 2)
    print("apt: list, search, show and candidate selection passed")


if __name__ == "__main__":
    main()
