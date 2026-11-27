#!/usr/bin/env python3
"""Read-only source-tree integrity audit. NEVER compiles or launches an EXE."""
import argparse
import hashlib
import re
from pathlib import Path

EXCLUDE={'SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt'}
BAD_EXT={'.exe','.dll','.obj','.o','.pch','.pdb','.lib','.pyc'}

def verify(root:Path):
    a=root/'SHA256SUMS.txt';b=root/'SOURCE_MANIFEST_SHA256.txt'
    if not a.is_file() or not b.is_file() or a.read_bytes()!=b.read_bytes():
        raise RuntimeError('Missing or inconsistent source integrity manifests')
    expected={}
    for line in a.read_text(encoding='utf-8').splitlines():
        m=re.fullmatch(r'([0-9a-f]{64})  (.+)',line)
        if not m:raise RuntimeError('Malformed source manifest line')
        name=m[2];path=Path(name)
        if path.is_absolute() or '..' in path.parts or name in expected or name in EXCLUDE:
            raise RuntimeError('Duplicate/unsafe source manifest path: '+name)
        expected[name]=m[1]
    seen={}
    for path in root.rglob('*'):
        if not path.is_file():continue
        rel=path.relative_to(root).as_posix()
        if rel in EXCLUDE:continue
        if path.suffix.lower() in BAD_EXT or any(x in path.parts for x in ('build','__pycache__','.git')):
            raise RuntimeError('Compiled/cache artifact in source-only tree: '+rel)
        seen[rel]=hashlib.sha256(path.read_bytes()).hexdigest()
    if seen!=expected:
        missing=sorted(set(expected)-set(seen));extra=sorted(set(seen)-set(expected))
        edited=sorted(k for k in seen.keys()&expected.keys() if seen[k]!=expected[k])
        raise RuntimeError(f'Source manifest mismatch: missing={missing[:10]}, extra={extra[:10]}, modified={edited[:10]}')
    for file in ('src/core/ProductionChangeSceneAdapter.cpp',
                 'src/core/AssemblyTrajectorySceneAdapter.cpp',
                 'src/core/ProductionWorkOrderGate.h',
                 'tests/production_work_order_gate_portable_tests.cpp'):
        if file not in expected:raise RuntimeError('Missing Sprint21 source: '+file)
    print(f'PASS: {len(seen)} tracked source files verified (no compiled executable)')
    return len(seen)

def main():
    p=argparse.ArgumentParser();p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);args=p.parse_args()
    verify(args.root.resolve())
if __name__=='__main__':main()
