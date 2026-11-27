#!/usr/bin/env python3
"""Sprint 28 source-only release audit, not a native compile/geometry verification."""
from pathlib import Path
import importlib.util
import hashlib
import re
ROOT=Path(__file__).resolve().parents[1]
REQUIRED=(
    'src/core/TopologyLineageReview.h',
    'src/core/OcctTopologyLineageAdapter.h',
    'src/core/OcctTopologyLineageAdapter.cpp',
    'src/core/DependencyRepairAdvisor.h',
    'src/core/RebuildFailureSceneAdapter.h',
    'src/core/RebuildFailureSceneAdapter.cpp',
    'src/core/EngineeringRevisionCascade.h',
    'src/core/EngineeringChangeGate.h',
    'src/core/EngineeringRevisionSceneAdapter.h',
    'src/core/EngineeringRevisionSceneAdapter.cpp',
    'tests/topology_lineage_review_portable_tests.cpp',
    'tests/dependency_repair_advisor_portable_tests.cpp',
    'tests/engineering_revision_cascade_portable_tests.cpp',
    'tests/engineering_change_gate_portable_tests.cpp',
    'tests/test_sprint28_integration_contracts.py',
    'SPRINT28_CONTINUE_HERE.md',
)

def verify():
    for name in REQUIRED:
        if not (ROOT/name).is_file():raise RuntimeError('Missing Sprint28 source: '+name)
    entries={}
    for line in (ROOT/'SHA256SUMS.txt').read_text().splitlines():
        digest,sep,rel=line.partition('  ')
        if not sep or not re.fullmatch('[0-9a-f]{64}',digest):
            raise RuntimeError('Invalid SHA256 line')
        file=ROOT/rel
        if not file.is_file() or hashlib.sha256(file.read_bytes()).hexdigest()!=digest:
            raise RuntimeError('Hash mismatch: '+rel)
        if rel in entries:raise RuntimeError('Duplicate manifest entry: '+rel)
        entries[rel]=digest
    actual={p.relative_to(ROOT).as_posix() for p in ROOT.rglob('*')
            if p.is_file() and p.name not in {'SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt'}
            and not p.name.endswith('.pyc')}
    if set(entries)!=actual:raise RuntimeError(f'Manifest contents mismatch: missing={actual-set(entries)}, extra={set(entries)-actual}')
    if (ROOT/'SOURCE_MANIFEST_SHA256.txt').read_bytes()!=(ROOT/'SHA256SUMS.txt').read_bytes():
        raise RuntimeError('Source manifests differ')
    for rel in entries:
        lowered=rel.lower()
        if any(piece in lowered for piece in ('pywinauto','uiautomation','ui_automation','sprint18_ui_scenarios')):
            raise RuntimeError('Prohibited GUI automation source: '+rel)
        if Path(rel).suffix.lower() in {'.exe','.dll','.pdb','.obj','.lib','.pch','.pyc'}:
            raise RuntimeError('Compiled artifact in source: '+rel)
    cmake=(ROOT/'CMakeLists.txt').read_text()
    count=len(re.findall(r'add_test\s*\(\s*NAME\s+[A-Za-z0-9_]+',cmake))
    if count!=130:raise RuntimeError('Native CTests changed: '+str(count))
    print(f'PASS: Sprint28 {len(entries)} tracked files verified, 130 native CTest registrations, automation/binaries excluded')
    return len(entries)
if __name__=='__main__':verify()
