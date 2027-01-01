"""Compares a DLL you have built with the one from the released archive.

    python tools/check.py out/wos9.dll WoS-City-1.1.zip

The linker writes the time of the build into the file (header, export table and build id); only these bytes may differ.
"""
import struct, sys, zipfile


def stamps(b):
    """offsets that depend on the time of the build"""
    pe = struct.unpack_from("<I", b, 60)[0]
    n, opt = struct.unpack_from("<H", b, pe + 6)[0], struct.unpack_from("<H", b, pe + 20)[0]
    free = set(range(pe + 8, pe + 12)) | set(range(pe + 24 + 64, pe + 24 + 68))
    sec = []
    for i in range(n):
        o = pe + 24 + opt + 40 * i
        size, va, raw, at = struct.unpack_from("<4I", b, o + 8)
        sec.append((va, max(size, raw), at))
        if b[o:o + 8].rstrip(b"\0") == b".buildid":
            free |= set(range(at, at + raw))
    for k in (0, 6):  # export table, debug table
        va = struct.unpack_from("<I", b, pe + 24 + 96 + 8 * k)[0]
        for a, s, at in sec:
            if va and a <= va < a + s:
                free |= set(range(at + va - a + 4, at + va - a + 8))
    return free


if len(sys.argv) != 3:
    sys.exit(__doc__)
a = open(sys.argv[1], "rb").read()
b = zipfile.ZipFile(sys.argv[2]).read("image/pc/wos9.dll")
if len(a) != len(b):
    sys.exit(f"different sizes: {len(a)} and {len(b)}")
skip = stamps(a)
bad = [i for i in range(len(a)) if a[i] != b[i] and i not in skip] if a != b else []
print("the same code and data" if not bad else f"{len(bad)} bytes differ, the first at 0x{bad[0]:x}")
sys.exit(bool(bad))
