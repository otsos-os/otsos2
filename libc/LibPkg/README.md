LibPkg is the native package-management library. Its implementation uses the
project's own native libc, LibArchive and LibCrypto. Host dpkg-deb, Python's
compression libraries and the host C runtime are interoperability test oracles;
they are not dependencies of the native implementation.

Current library interfaces cover Debian version ordering, control paragraphs,
binary dependency relations, catalogue imports, dependency selection, registry
configuration and streaming reads of Debian binary packages. The dependency
solver selects packages; installation sequencing and transactions are separate
work still to be implemented.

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

The `progs/packages` frontend now downloads archives through the verified
repository transport, stages and validates every `.deb`, applies regular files,
directories and links with in-process rollback, records per-package manifests,
updates installed state, and supports install, upgrade and remove plans.
The `apt --force-overwrite` change option permits replacing existing files that
are not owned by the package database.
Maintainer scripts, conffile merging and crash recovery remain unfinished.
ChainFS directory-entry rename is not a crash-atomic transaction, so the
installer deliberately keeps a visible `.apt-transaction` guard after an
unclean interruption instead of claiming durable transaction recovery.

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
