#!/usr/bin/env python3
"""Vector generator for the LibCrypto/LibTLS host tests.

Uses only the Python standard library, so these vectors are an independent
implementation of the same primitives: hashlib for the hashes, hmac for
HMAC and a direct transcription of RFC 5869 for HKDF.
"""
import hashlib
import hmac
import os
import random
import sys

VC = sys.argv[1] if len(sys.argv) > 1 else "vectors"
random.seed(0x057505)

HASHES = {
    "sha256": (hashlib.sha256, 32),
    "sha384": (hashlib.sha384, 48),
    "sha512": (hashlib.sha512, 64),
}


def rnd(n):
    return bytes(random.randrange(256) for _ in range(n))


def hx(b):
    return b.hex()


def hkdf_extract(h, salt, ikm):
    if not salt:
        salt = b"\x00" * h().digest_size
    return hmac.new(salt, ikm, h).digest()


def hkdf_expand(h, prk, info, length):
    out = b""
    t = b""
    i = 1
    while len(out) < length:
        t = hmac.new(prk, t + info + bytes([i]), h).digest()
        out += t
        i += 1
    return out[:length]


with open(os.path.join(VC, "hash.txt"), "w") as f:
    for name, (h, _) in HASHES.items():
        for _ in range(20):
            m = rnd(random.randrange(0, 200))
            f.write("kind=%s\nmsg=%s\ndigest=%s\n\n" % (name, hx(m), hx(h(m).digest())))

with open(os.path.join(VC, "hmac.txt"), "w") as f:
    for name, (h, _) in HASHES.items():
        for _ in range(20):
            k = rnd(random.randrange(0, 100))
            m = rnd(random.randrange(0, 300))
            f.write("kind=%s\nkey=%s\nmsg=%s\nmac=%s\n\n"
                    % (name, hx(k), hx(m), hx(hmac.new(k, m, h).digest())))

with open(os.path.join(VC, "hkdf.txt"), "w") as f:
    for name, (h, size) in HASHES.items():
        for _ in range(20):
            ikm = rnd(random.randrange(1, 80))
            salt = rnd(random.randrange(0, 60))
            info = rnd(random.randrange(0, 60))
            length = random.randrange(1, 4 * size + 1)
            prk = hkdf_extract(h, salt, ikm) if salt else hkdf_extract(h, b"", ikm)
            okm = hkdf_expand(h, prk, info, length)
            if not salt:
                salt = b"\x00" * size
                prk = hkdf_extract(h, salt, ikm)
                okm = hkdf_expand(h, prk, info, length)
            f.write("kind=%s\nikm=%s\nsalt=%s\ninfo=%s\nlen=%d\nprk=%s\nokm=%s\n\n"
                    % (name, hx(ikm), hx(salt), hx(info), length, hx(prk), hx(okm)))


def hkdf_label(h, secret, label, context, length):
    full = b"tls13 " + label
    info = (length.to_bytes(2, "big") + bytes([len(full)]) + full +
            bytes([len(context)]) + context)
    return hkdf_expand(h, secret, info, length)


with open(os.path.join(VC, "label.txt"), "w") as f:
    for name, (h, size) in HASHES.items():
        if name == "sha512":
            continue
        for _ in range(20):
            secret = rnd(size)
            label = random.choice([b"c ap traffic", b"s ap traffic",
                                   b"derived", b"res master", b"key",
                                   b"iv", b"finished", b"res binder",
                                   b"c hs traffic", b"exp master"])
            context = rnd(random.randrange(0, 64))
            length = random.randrange(1, 3 * size + 1)
            out = hkdf_label(h, secret, label, context, length)
            f.write("kind=%s\nlabel=%s\nsecret=%s\ncontext=%s\n"
                    "len=%d\nout=%s\n\n"
                    % (name, hx(label), hx(secret), hx(context),
                       length, hx(out)))


def tls12_prf(h, secret, label, seed, length):
    """RFC 5246 section 5: P_hash with HMAC, label || seed as the seed."""
    def p_hash(secret, seed, length):
        out = b""
        a = seed
        while len(out) < length:
            a = hmac.new(secret, a, h).digest()
            out += hmac.new(secret, a + seed, h).digest()
        return out[:length]
    return p_hash(secret, label + seed, length)


with open(os.path.join(VC, "prf.txt"), "w") as f:
    for name, (h, size) in HASHES.items():
        if name == "sha512":
            continue
        for _ in range(15):
            secret = rnd(random.randrange(1, 64))
            seed = rnd(random.randrange(0, 64))
            label = random.choice([b"master secret", b"key expansion",
                                   b"extended master secret",
                                   b"client finished", b"server finished",
                                   b"test label"])
            length = random.randrange(1, 3 * size + 1)
            out = tls12_prf(h, secret, label, seed, length)
            f.write("what=prf kind=%s secret=%s seed=%s len=%d "
                    "label=%s out=%s\n\n"
                    % (name, hx(secret), hx(seed), length, hx(label),
                       hx(out)))

    # master secret and key block, the two wrappers over the PRF
    for name, (h, size) in HASHES.items():
        if name == "sha512":
            continue
        for _ in range(10):
            premaster = rnd(random.randrange(1, 48))
            cr = rnd(32)
            sr = rnd(32)
            master = tls12_prf(h, premaster, b"master secret", cr + sr, 48)
            ems = tls12_prf(h, premaster, b"extended master secret",
                            rnd(32) if False else h(bytes()).digest(), 48)
            session_hash = h(rnd(random.randrange(1, 200))).digest()
            ems = tls12_prf(h, premaster, b"extended master secret",
                            session_hash, 48)
            kb_len = 2 * size + 8
            block = tls12_prf(h, master, b"key expansion", sr + cr, kb_len)
            f.write("what=ms kind=%s premaster=%s cr=%s sr=%s master=%s "
                    "session_hash=%s ems=%s kblen=%d keyblock=%s\n\n"
                    % (name, hx(premaster), hx(cr), hx(sr), hx(master),
                       hx(session_hash), hx(ems), kb_len, hx(block)))

print("prf.txt written to", VC)
