"""Exercise the production apt-cache and registry consumer on the host."""

import os
import pathlib
import subprocess

ROOT = pathlib.Path(__file__).resolve().parent
BINARY = ROOT / "build/apt-cache"
FIXTURES = ROOT / "build/cache-fixtures"


def run(arguments, expected=0, environment=None, output=subprocess.PIPE):
    if environment is None:
        environment = os.environ.copy()
    environment.setdefault("ASAN_OPTIONS", "detect_leaks=0")
    result = subprocess.run([str(BINARY), *map(str, arguments)], stdout=output,
                            stderr=subprocess.PIPE, env=environment)
    assert b"Sanitizer" not in result.stderr, result.stderr
    assert b"runtime error:" not in result.stderr, result.stderr
    assert result.returncode == expected, (arguments, result.stderr)
    return result.stdout


def fields(text):
    paragraphs = []
    for paragraph in text.strip().split("\n\n"):
        values = {}
        name = None
        for line in paragraph.splitlines():
            if line.startswith((" ", "\t")):
                values[name] += "\n" + line
            else:
                name, value = line.split(":", 1)
                values[name] = value.strip()
        paragraphs.append(values)
    return paragraphs


def main():
    FIXTURES.mkdir(parents=True, exist_ok=True)
    packages = []

    def package(name, version, architecture, description):
        paragraph = (f"Package: {name}\nVersion: {version}\n"
                     f"Architecture: {architecture}\nMaintainer: Native <n@example.org>\n"
                     f"Description: {description}\n native long text\n .\n final line\n"
                     "Homepage: https://example.org/\nX-Native-Field: preserved\n")
        packages.append(paragraph)
        return paragraph

    alpha_old = package("alpha", "1.0~rc1-1", "amd64", "old alpha")
    beta = package("beta", "2.0", "amd64", "Native beta tool")
    alpha_new = package("alpha", "1:1.0-2", "amd64", "Native alpha tool")
    alpha_middle = package("alpha", "1.0-10", "amd64", "intermediate alpha")
    alpha_foreign = package("alpha", "5:9.0-1", "arm64", "Foreign alpha tool")
    docs = package("native-docs", "1", "all", "Shared documentation")
    index = FIXTURES / "Packages"
    index.write_text("\n".join(packages))
    base = ["--with-source", index]
    assert run([*base, "pkgnames"]) == b"alpha\nbeta\nnative-docs\n"
    assert run([*base, "pkgnames", "na"]) == b"native-docs\n"
    assert run([*base, "search", "native", "tool"]) == (
        b"alpha - Native alpha tool\nbeta - Native beta tool\n")
    assert run([*base, "--names-only", "search", "native"]) == (
        b"native-docs - Shared documentation\n")
    assert run([*base, "search", "FINAL"]) == (
        b"alpha - Native alpha tool\nbeta - Native beta tool\n"
        b"native-docs - Shared documentation\n")
    assert run([*base, "search", "absent"]) == b""
    assert run([*base, "--no-all-versions", "show", "alpha"]).decode() == alpha_new + "\n"
    assert run([*base, "show", "alpha"]).decode() == (
        alpha_new + "\n" + alpha_middle + "\n" + alpha_old + "\n")
    assert run([*base, "show", "alpha=1.0-10"]).decode() == alpha_middle + "\n"
    assert run([*base, "show", "alpha:arm64"]).decode() == alpha_foreign + "\n"
    assert run([*base, "--architecture", "arm64", "show", "alpha"]).decode() == alpha_foreign + "\n"
    assert run([*base, "show", "native-docs"]).decode() == docs + "\n"
    assert run([*base, "policy", "alpha"]).decode().startswith("alpha:\n  Candidate: 1:1.0-2\n")
    run([*base, "show", "absent"], 1)
    run([*base, "show", "alpha=absent"], 1)
    run([*base, "show", "beta", "absent"])
    for arguments in ([], ["--unknown"], ["--with-source"],
                      [*base, "unknown"], [*base, "show"],
                      [*base, "pkgnames", "alpha", "beta"]):
        run(arguments, 2)
    run(["--help"])
    run(["pkgnames"], 1)
    run(["--with-source", FIXTURES / "missing", "pkgnames"], 1)
    # Read the same files through the real application's configuration code.
    lists = FIXTURES / "lists"
    path = lists / "test/main/binary-amd64/Packages"
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(index.read_text())
    environment = dict(os.environ, PM_TEST_LISTS=str(lists))
    assert run(["pkgnames"], environment=environment) == run([*base, "pkgnames"])
    environment["PM_TEST_CHANGE"] = "1"
    assert run(["show", "alpha"], environment=environment) == run([*base, "show", "alpha"])
    environment["PM_TEST_BAD_TYPE"] = "1"
    run(["pkgnames"], 1, environment)
    bad = FIXTURES / "broken-Packages"
    bad.write_text(beta + "\nPackage: corrupted\nVersion: ?\nArchitecture: amd64\n")
    assert run(["--with-source", bad, "pkgnames"], 1) == b""
    # Debian apt-cache reads only these fixtures, with cache writes disabled.
    empty = FIXTURES / "empty"
    empty.mkdir(exist_ok=True)
    oracle = ["apt-cache", "-o", f"Dir::State::lists={empty}",
              "-o", "Dir::State::status=/dev/null", "-o", "Dir::Cache::pkgcache=",
              "-o", "Dir::Cache::srcpkgcache=", "-o", "Dir::Etc::sourcelist=/dev/null",
              "-o", f"Dir::Etc::sourceparts={empty}", "--with-source", str(index)]
    comparisons = 0
    for arguments in (["--no-all-versions", "show", "alpha"],
                      ["show", "alpha=1.0-10"], ["show", "beta"],
                      ["show", "native-docs"]):
        expected = subprocess.run([*oracle, *arguments], capture_output=True, check=True)
        observed = run([*base, *arguments])
        expected_fields = fields(expected.stdout.decode())
        for paragraph in expected_fields:
            if paragraph.get("Description-md5") == "":
                paragraph.pop("Description-md5")
        assert fields(observed.decode()) == expected_fields, arguments
        comparisons += 1
    for arguments in (["search", "native", "tool"], ["--names-only", "search", "native"],
                      ["pkgnames"], ["pkgnames", "na"]):
        # Debian repositories publish one current version per architecture in
        # each index. Use that projection for description-search comparisons.
        current = FIXTURES / "current/Packages"
        current.parent.mkdir(exist_ok=True)
        current.write_text("\n".join((alpha_new, beta, docs)))
        expected = subprocess.run([*oracle[:-1], str(current), *arguments],
                                  capture_output=True, check=True)
        observed = run([*base, *arguments])
        assert set(observed.splitlines()) == set(expected.stdout.splitlines()), (
            arguments, observed, expected.stdout, expected.stderr)
        comparisons += 1
    for left, right in (("1:1.0-2", "1.0-10"), ("1.0-10", "1.0~rc1-1")):
        subprocess.run(["dpkg", "--compare-versions", left, "gt", right], check=True)
    if pathlib.Path("/dev/full").exists():
        with open("/dev/full", "wb", buffering=0) as stream:
            run([*base, "show", "alpha"], 1, output=stream)
    print(f"apt-cache: {comparisons} Debian comparisons and query/registry/error cases passed")


if __name__ == "__main__":
    main()
