LibOpenPGP is the native OpenPGP parser and verifier used by the package
manager. It contains no repository, registry, filesystem, network or CLI code.
Callers provide complete keyring, message and signature byte sequences and own
the trust policy around them.

The current API supports:

- binary public keyrings and keyrings containing multiple consecutive
  ASCII-armored public-key blocks;
- armor CRC24 validation;
- old and new OpenPGP packet headers, including partial body lengths;
- version 4 RSA public keys and signing subkeys;
- version 4 detached binary signatures;
- version 4 cleartext signatures with dash unescaping and canonical CRLF;
- SHA-1, SHA-256, SHA-384 and SHA-512 RSA PKCS#1 verification;
- issuer fingerprint and key-id matching.

`make -C libc/LibOpenPGP/tests check` runs only on the host. It compares the
recovered text from the locally cached Debian trixie InRelease with `gpgv`,
verifies its RSA-4096 signatures against Debian's archive keyring, and builds
two independent armored keys plus a detached signature through OpenSSL. The
generated checks verify that a signature by the second block succeeds and that
trailing non-armor data is rejected. Production code never invokes either host
tool.

EdDSA OpenPGP signatures, v5/v6 keys, key self-signature validation, revocation
and expiration policy remain unfinished. Those policy decisions belong to the
package-manager program even after the missing packet formats are implemented.
