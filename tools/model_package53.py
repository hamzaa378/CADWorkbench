"""Inspect a CADWorkbench .cadmodel package, or extract its exact scene bytes.
This is integrity verification, not authentication or geometry validation.
Use the application to validate a trusted scene before editing/insertion.
"""
import argparse
import hashlib
import json
from pathlib import Path
import unicodedata

MAGIC = b"CADWORKBENCH-MODEL-1\n"
MAX_PAYLOAD = 32 * 1024 * 1024
MAX_HEADER = 16384
KEYS = {"schema", "name", "author", "version", "license", "bytes", "sha256"}

def valid_field(s, limit, required=False):
    if not isinstance(s, str):
        return False
    try:
        units = len(s.encode("utf-16-le")) // 2
    except UnicodeEncodeError:
        return False
    return (units <= limit and (not required or bool(s.strip())) and
            all(unicodedata.category(c) not in {"Cc", "Zl", "Zp"} for c in s))

def decode(data):
    if len(data) > MAX_PAYLOAD + MAX_HEADER + len(MAGIC) + 1 or not data.startswith(MAGIC):
        raise ValueError("Unsupported or oversized package")
    end = data.find(b"\n", len(MAGIC))
    if end < 0 or end - len(MAGIC) >= MAX_HEADER:
        raise ValueError("Invalid header")
    header = json.loads(data[len(MAGIC):end].decode("utf-8"))
    scene = data[end+1:]
    if not isinstance(header, dict) or set(header) != KEYS or type(header["schema"]) not in (int,float) or header["schema"] != 1:
        raise ValueError("Unsupported schema")
    if not all(valid_field(header[k],n,r) for k,n,r in
               (("name",120,True),("author",120,False),("version",40,True),("license",240,False))):
        raise ValueError("Invalid metadata")
    if (not 0 < len(scene) <= MAX_PAYLOAD or type(header["bytes"]) not in (int,float)
        or header["bytes"] != len(scene) or header["sha256"] != hashlib.sha256(scene).hexdigest()):
        raise ValueError("Payload length or SHA-256 mismatch")
    return header, scene

def read(path):
    path=Path(path)
    if path.is_symlink() or not path.is_file():
        raise ValueError("Not a regular package file")
    with path.open("rb") as f:
        data=f.read(MAX_PAYLOAD+MAX_HEADER+len(MAGIC)+2)
    return decode(data)

def extract(path, scene):
    path=Path(path)
    if path.suffix.lower() != ".cadscene":
        raise ValueError("Use a .cadscene destination")
    with path.open("xb") as f:
        f.write(scene)

def compare_revisions(first,second):
    a,scene_a=first;b,scene_b=second
    if (a["name"],a["author"])!=(b["name"],b["author"]):
        return "DIFFERENT_DECLARED_FAMILY"
    same=scene_a==scene_b
    if a["version"]==b["version"]:
        if not same:return "VERSION_CONFLICT"
        if a["license"]!=b["license"]:return "TERMS_CONFLICT"
        return "SAME_REVISION_BYTES"
    return "DIFFERENT_LABEL_SAME_BYTES" if same else "DIFFERENT_LABEL_DIFFERENT_BYTES"

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package",type=Path)
    group=parser.add_mutually_exclusive_group()
    group.add_argument("--extract",type=Path)
    group.add_argument("--compare",type=Path)
    args=parser.parse_args()
    header,scene=read(args.package)
    print(json.dumps(header,ensure_ascii=True,indent=2))
    print("PASS: byte integrity only; not a signature or geometry check.")
    if args.compare:
        print(compare_revisions((header,scene),read(args.compare)))
        print("Self-declared labels and scene-byte comparison only; not authenticated revision history.")
    if args.extract:
        extract(args.extract,scene)
        print("Extracted independent copy:",args.extract)
if __name__=="__main__":
    main()
