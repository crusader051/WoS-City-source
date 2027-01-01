"""Takes the pictures and shader numbers that are NOT kept in this repository out of the released archive.

    python tools/get_parts.py WoS-City-1.1.zip

They are built into the released wos9.dll and launcher byte for byte; parts.json says where. Nothing is downloaded.
"""
import hashlib, json, os, re, struct, sys, zipfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WHERE = {"wos9.dll": "image/pc/wos9.dll", "Web of Shadows.exe": "Web of Shadows.exe"}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    parts = json.load(open(os.path.join(ROOT, "tools", "parts.json")))
    z = zipfile.ZipFile(sys.argv[1])
    have = {}
    for name, want in parts["from"].items():
        have[name] = z.read(WHERE[name])
        if hashlib.sha256(have[name]).hexdigest() != want["sha256"]:
            sys.exit(f"{name}: this is not the file of release W1.1")
    for f in parts["files"]:
        b = have[f["file"]][f["offset"]:f["offset"] + f["size"]]
        if hashlib.sha256(b).hexdigest() != f["sha256"]:
            sys.exit(f"{f['to']}: wrong bytes")
        path = os.path.join(ROOT, f["to"])
        os.makedirs(os.path.dirname(path), exist_ok=True)
        open(path, "wb").write(b)
        print(f["to"], len(b))
    for name in ("symps.inc", "suitps.inc"):  # shader tables: the template names the array, the numbers come from the DLL
        path = os.path.join(ROOT, "src", "suit", name)

        def numbers(m):
            a = parts["arrays"][m[1]]
            v = struct.unpack_from(f"<{a['count']}I", have[a["file"]], a["offset"])
            return ",".join(f"0x{x:x}u" for x in v)

        text = open(path + ".in", encoding="utf-8").read()
        open(path, "w", encoding="utf-8", newline="\n").write(re.sub(r"@(\w+)@", numbers, text))
        print("src/suit/" + name)


main()
