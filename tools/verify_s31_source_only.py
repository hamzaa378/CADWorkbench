#!/usr/bin/env python3
"""Sprint 31 source-only integrity gate (NO native compilation or GUI testing)."""
from __future__ import annotations
import hashlib
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
EXCLUDE_SUFFIXES = {'.exe','.dll','.pdb','.obj','.o','.so','.pyc','.pyo','.pyd'}
REQUIRED = (
    'src/core/MultiWitnessLineage29.h',
    'src/core/OcctMultiWitnessAdapter29.h',
    'src/core/OcctMultiWitnessAdapter29.cpp',
    'src/core/AssemblyJointPosePlanner29.h',
    'src/core/ArticulatedPoseSceneBridge29.h',
    'src/core/ArticulatedPoseSceneBridge29.cpp',
    'src/core/EngineeringRevisionChain29.h',
    'src/core/EngineeringHistorySceneAdapter29.h',
    'src/core/EngineeringHistorySceneAdapter29.cpp',
    'tests/multi_witness_lineage_29_portable_tests.cpp',
    'tests/assembly_joint_pose_planner_29_portable_tests.cpp',
    'tests/engineering_revision_chain_29_portable_tests.cpp',
    'tests/test_sprint29_native_integration_contracts.py',
    'SPRINT29_CONTINUE_HERE.md',
    'src/core/IncrementalRegeneration30.h',
    'src/core/RevisionJournal30.h',
    'src/core/SheetMetalWorkflow30.h',
    'src/core/DrawingReassociation30.h',
    'src/core/SavedEngineeringWorkflows30.h',
    'src/core/SavedEngineeringWorkflows30.cpp',
    'src/core/ManualTopologyReselect30.h',
    'src/core/ManualTopologyReselect30.cpp',
    'src/core/SceneRecoveryJournal30.h',
    'src/core/SceneRecoveryJournal30.cpp',
    'src/core/LargeDocumentLoadPolicy30.h',
    'src/core/LargeDocumentLoadPreflight30.h',
    'src/core/LargeDocumentLoadPreflight30.cpp',
    'tests/incremental_regeneration_30_portable_tests.cpp',
    'tests/revision_journal_30_portable_tests.cpp',
    'tests/sheet_metal_workflow_30_portable_tests.cpp',
    'tests/drawing_reassociation_30_portable_tests.cpp',
    'tests/large_document_load_30_portable_tests.cpp',
    'tests/test_sprint30_native_workflow_contracts.py',
    'SPRINT30_CONTINUE_HERE.md',
    'src/core/AtomicRegeneration31.h',
    'src/core/DrawingCascade31.h',
    'src/core/AutosavePolicy31.h',
    'src/core/AutosaveJournal31.h',
    'src/core/ReviewedTopologyCommit31.h',
    'src/core/ReviewedTopologyCommit31.cpp',
    'src/core/DetachedAutosave31.h',
    'src/core/DetachedAutosave31.cpp',
    'tests/atomic_regeneration_31_portable_tests.cpp',
    'tests/drawing_cascade_31_portable_tests.cpp',
    'tests/autosave_policy_31_portable_tests.cpp',
    'tests/autosave_journal_31_portable_tests.cpp',
    'tests/test_sprint31_native_contracts.py',
    'SPRINT31_CONTINUE_HERE.md',
)

def fail(why: str) -> None:
    raise SystemExit('FAIL: ' + why)

def parse_manifest(path: Path) -> dict[str,str]:
    lines = path.read_text(encoding='utf-8').splitlines()
    entries = {}
    for line in lines:
        if not re.fullmatch(r'[a-f0-9]{64}  .+', line):
            fail('Malformed manifest entry in ' + path.name)
        sha, rel = line.split('  ', 1)
        item = Path(rel)
        if item.is_absolute() or '..' in item.parts or '\\' in rel or rel in entries:
            fail('Unsafe or duplicate source name: ' + rel)
        entries[rel] = sha
    return entries

def main() -> None:
    manifests = [parse_manifest(ROOT / name) for name in
                 ('SHA256SUMS.txt', 'SOURCE_MANIFEST_SHA256.txt')]
    if not manifests[0] or manifests[0] != manifests[1]:
        fail('Source hash manifests differ')
    for rel in REQUIRED:
        if rel not in manifests[0]:
            fail('Required Sprint31 file untracked: ' + rel)
    for rel, expected in manifests[0].items():
        target = ROOT / rel
        if not target.is_file() or hashlib.sha256(target.read_bytes()).hexdigest() != expected:
            fail('Source missing or has unexpected hash: ' + rel)
        if any(x.lower() in rel.lower() for x in ('ui_automation','pywinauto','__pycache__')):
            fail('UI automation/cache must not be released: ' + rel)
        if target.suffix.lower() in EXCLUDE_SUFFIXES:
            fail('Binary/cache file tracked: ' + rel)
    actual = {p.relative_to(ROOT).as_posix() for p in ROOT.rglob('*') if p.is_file()
              and p.name not in ('SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt')
              and '__pycache__' not in p.parts and '.git' not in p.parts}
    if actual != set(manifests[0]):
        fail('Manifest does not precisely cover the released source files: ' +
             str(sorted(actual.symmetric_difference(manifests[0]))[:10]))
    cmake = (ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
    for rel in REQUIRED:
        if rel.startswith('src/core/') and rel not in cmake:
            fail('Native/portable source missing CMake registration: '+rel)
    reg = (ROOT/'tools/run_portable_regressions.py').read_text(encoding='utf-8')
    for rel in REQUIRED:
        if rel.startswith('tests/') and rel.endswith('_portable_tests.cpp') and Path(rel).name not in reg:
            fail('Portable regression not registered: ' + rel)
    print(f'PASS: Sprint31 SHA-256 source inventory ({len(manifests[0])} tracked files), no UI automation/binaries')

if __name__ == '__main__':
    main()
