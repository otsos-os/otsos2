LibPkg is the native package-management library. Its implementation uses the
project's own native libc, LibArchive and LibCrypto. Host dpkg-deb, Python's
compression libraries and the host C runtime are interoperability test oracles;
they are not dependencies of the native implementation.

Current library interfaces cover Debian version ordering, control paragraphs,
binary dependency relations, catalogue imports, dependency selection, registry
configuration and streaming reads of Debian binary packages. The dependency
solver selects packages. The native frontend controls installation sequencing
and the filesystem transaction.

`pkg_deb_open` validates the ar container and identifies its control/data
members. `pkg_deb_stream` decompresses a member into a caller's output callback.
`pkg_deb_walk` delivers tar entry BEGIN/DATA/END callbacks directly from that
stream. `pkg_deb_control` parses and imports the single control paragraph.
Tar metadata and file data remain streaming; the control paragraph is owned
memory. Callers must wait for successful completion, including compressed
checksums and tar trailers, before committing installation changes.

The current decoders support uncompressed, gzip and XZ/LZMA2 members. Zstd,
bzip2 and legacy LZMA are recognized but report `PKG_EUNSUPPORTED`. XZ filter
chains and concatenated compressed streams are not implemented yet. These
gaps prevent claiming full Debian archive compatibility.

Configuration lives in the userspace `packages` registry hive. Repository
definitions are under `packages.repositories`, dependency policy under
`packages.policy`, trust policy under `packages.trust`, and installation paths
under `packages.paths`. There are no configurable resource limits or fixed
memory/control-size caps. Allocations grow with the input and report allocation
or integer-overflow errors. No trusted public keys are currently bundled.

The `progs/packages` frontend plans changes against installed state and
prepares verified archives before opening a filesystem transaction. It
rechecks installed state and loads the ownership manifests inside the
transaction, then publishes the files, status and manifests together.
`apt update` stages verified indexes before opening a publication
transaction on the lists volume. The `--force-overwrite` option permits
replacing files owned outside the package database. Maintainer scripts and
conffile merging remain unfinished.

Native library builds:

```sh
make -C libc/LibPkg
make -C libc/LibArchive CC=clang AR=llvm-ar
```

Host checks, authorized by the user for this task:

```sh
make -C libc/LibPkg/tests check
make -C libc/LibPkg/tests check-deb
```

Both targets compile the production parser/solver/decompressor sources with
ASan and UBSan. `check-deb` builds real packages using Debian's dpkg-deb,
compares control metadata and decompressed data tar byte for byte, compares
per-entry metadata and SHA256, and injects allocation/read/output failures.
It also covers control metadata larger than the removed 1/16 MiB thresholds,
fragmented GNU/PAX/ustar streams, and malformed/truncated archives.
Fixtures remain under `tests/build`. No packages are installed, no maintainer
scripts are executed, and no QEMU or otsos runtime tests are launched.
