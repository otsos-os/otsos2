"""Host interoperability checks against GnuPG and Debian archive data."""

import os
import pathlib
import subprocess
import tempfile
import time
import base64
import hashlib


ROOT = pathlib.Path(__file__).resolve().parent
PROBE = ROOT / "build/openpgp-probe"
DEBIAN_KEYRING = pathlib.Path("/usr/share/keyrings/debian-archive-keyring.pgp")
DEBIAN_INRELEASE = pathlib.Path(
    "/var/lib/apt/lists/deb.debian.org_debian_dists_trixie_InRelease"
)


def run(*arguments, check=True, env=None):
    if env is None:
        env = os.environ.copy()
    env.setdefault("ASAN_OPTIONS", "detect_leaks=0")
    return subprocess.run(arguments, check=check, capture_output=True, env=env)


def debian_check():
    if not DEBIAN_KEYRING.exists() or not DEBIAN_INRELEASE.exists():
        print("Debian InRelease fixture unavailable; generated checks continue")
        return
    expected = run(
        "gpgv",
        "--keyring",
        str(DEBIAN_KEYRING),
        "--output",
        "-",
        str(DEBIAN_INRELEASE),
    ).stdout
    observed = run(
        str(PROBE), "clear", str(DEBIAN_KEYRING), str(DEBIAN_INRELEASE)
    ).stdout
    assert observed == expected
    damaged = bytearray(DEBIAN_INRELEASE.read_bytes())
    damaged[damaged.index(b"Origin: Debian") + 8] ^= 1
    with tempfile.NamedTemporaryFile() as changed:
        changed.write(damaged)
        changed.flush()
        result = run(
            str(PROBE), "clear", str(DEBIAN_KEYRING), changed.name, check=False
        )
    assert result.returncode == 1
    print("System Debian trixie RSA-4096 keyring passed")


def mpi(value):
    value = value.lstrip(b"\0") or b"\0"
    bits = (len(value) - 1) * 8 + value[0].bit_length()
    return bits.to_bytes(2, "big") + value


def packet(tag, body):
    size = len(body)
    if size < 192:
        length = bytes([size])
    elif size < 8384:
        size -= 192
        length = bytes([(size >> 8) + 192, size & 255])
    else:
        length = b"\xff" + len(body).to_bytes(4, "big")
    return bytes([0xC0 | tag]) + length + body


def crc24(data):
    crc = 0xB704CE
    for byte in data:
        crc ^= byte << 16
        for _ in range(8):
            crc <<= 1
            if crc & 0x1000000:
                crc ^= 0x1864CFB
    return crc & 0xFFFFFF


def armor(label, data):
    encoded = base64.b64encode(data)
    lines = [
        encoded[index : index + 64]
        for index in range(0, len(encoded), 64)
    ]
    checksum = base64.b64encode(crc24(data).to_bytes(3, "big"))
    return b"\n".join(
        [f"-----BEGIN PGP {label}-----".encode(), b"", *lines,
         b"=" + checksum, f"-----END PGP {label}-----".encode(), b""]
    )


def generated_check():
    with tempfile.TemporaryDirectory() as directory:
        base = pathlib.Path(directory)
        private_first = base / "private-first.pem"
        private_second = base / "private-second.pem"
        public = base / "trusted.asc"
        public_trailing = base / "trusted-trailing.asc"
        sign_input = base / "sign-input"
        raw_signature = base / "raw-signature"
        for private in (private_first, private_second):
            run(
                "openssl", "genpkey", "-quiet", "-algorithm", "RSA",
                "-pkeyopt", "rsa_keygen_bits:2048", "-out", str(private)
            )
        data = base / "Release"
        signature = base / "Release.gpg"
        data.write_bytes(b"Origin: otsos\nSuite: test\n")
        exponent = (65537).to_bytes(3, "big")
        created = int(time.time()).to_bytes(4, "big")
        armored_keys = []
        for private in (private_first, private_second):
            modulus_text = run(
                "openssl", "rsa", "-in", str(private), "-noout",
                "-modulus"
            ).stdout.decode().strip()
            modulus = bytes.fromhex(modulus_text.split("=", 1)[1])
            key_body = (
                b"\x04" + created + b"\x01" + mpi(modulus) + mpi(exponent)
            )
            armored_keys.append(armor("PUBLIC KEY BLOCK", packet(6, key_body)))
        public.write_bytes(b"\n".join(armored_keys))
        hashed = b"\x04\x00\x01\x08\x00\x00"
        trailer = b"\x04\xff" + len(hashed).to_bytes(4, "big")
        signed = data.read_bytes() + hashed + trailer
        sign_input.write_bytes(signed)
        run(
            "openssl", "dgst", "-sha256", "-sign", str(private_second),
            "-out", str(raw_signature), str(sign_input)
        )
        digest = hashlib.sha256(signed).digest()
        signature_body = (
            hashed + b"\x00\x00" + digest[:2] + mpi(raw_signature.read_bytes())
        )
        signature.write_bytes(armor("SIGNATURE", packet(2, signature_body)))
        valid = run(
            str(PROBE), "detached", str(public), str(data), str(signature),
            check=False,
        )
        assert valid.returncode == 0, valid.stderr
        public_trailing.write_bytes(public.read_bytes() + b"not armor\n")
        trailing = run(
            str(PROBE), "detached", str(public_trailing), str(data),
            str(signature), check=False,
        )
        assert trailing.returncode == 1
        changed = base / "changed"
        changed.write_bytes(data.read_bytes() + b"changed\n")
        result = run(
            str(PROBE),
            "detached",
            str(public),
            str(changed),
            str(signature),
            check=False,
        )
        assert result.returncode == 1
    print("Generated multi-block keyring and detached RSA cases passed")


def main():
    debian_check()
    generated_check()


if __name__ == "__main__":
    main()
