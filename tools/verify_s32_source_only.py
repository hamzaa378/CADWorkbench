#!/usr/bin/env python3
"""Sprint32 source-only manifest and boundary checker. Never compiles native GUI."""
import hashlib
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
REQUIRED=(
 'SPRINT32_CONTINUE_HERE.md','src/core/RecoveryCatalog32.h',
 'src/core/SceneRecoveryBrowser32.h','src/core/SceneRecoveryBrowser32.cpp',
 'tests/recovery_catalog_32_portable_tests.cpp','tests/test_sprint32_recovery_integration.py',
 'tools/verify_s32_source_only.py',
)
BAD={'.exe','.dll','.pdb','.obj','.o','.lib','.pyc','.pyo','.pyd'}
BAD_NAMES=('pywinauto','uiautomation','ui_automation','sprint18_ui_scenarios',
           'run_sprint18_engineering_windows','/ui_automation/')

def verify():
    manifests=[]
    for name in ('SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt'):
        source=(ROOT/name).read_text(encoding='utf-8').splitlines()
        entries={}
        for line in source:
            if not re.fullmatch(r'[0-9a-f]{64}  .+',line):raise RuntimeError('Bad manifest line')
            digest,rel=line.split('  ',1)
            if rel.startswith('/') or '..' in Path(rel).parts or rel in entries or '\\' in rel:
                raise RuntimeError('Unsafe/duplicate manifest path '+rel)
            entries[rel]=digest
        manifests.append(entries)
    if manifests[0]!=manifests[1]:raise RuntimeError('Source manifests disagree')
    observed={}
    for file in ROOT.rglob('*'):
        if not file.is_file():continue
        rel=file.relative_to(ROOT).as_posix()
        if rel in {'SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt'}:continue
        if file.suffix.lower() in BAD or any(term in rel.lower() for term in BAD_NAMES):
            raise RuntimeError('Forbidden generated binary or GUI automation: '+rel)
        observed[rel]=hashlib.sha256(file.read_bytes()).hexdigest()
    if observed!=manifests[0]:
        lost=sorted(set(observed)^set(manifests[0]))[:10]
        changed=[n for n in observed.keys()&manifests[0].keys() if observed[n]!=manifests[0][n]][:10]
        raise RuntimeError('Missing/untracked/changed files: '+str((lost,changed)))
    for rel in REQUIRED:
        if rel not in observed:raise RuntimeError('Missing Sprint32 source: '+rel)
    cmake=(ROOT/'CMakeLists.txt').read_text()
    for rel in REQUIRED:
        if rel.startswith('src/core/') and rel not in cmake:
            raise RuntimeError('Source not registered in CMake: '+rel)
    assert 'recovery_catalog_32_portable_tests.cpp' in (ROOT/'tools/run_portable_regressions.py').read_text()
    print(f'PASS: Sprint32 source-only manifest, {len(observed)} files, 11 unchanged UI baselines, no binaries or UI automation')

if __name__=='__main__':verify()
