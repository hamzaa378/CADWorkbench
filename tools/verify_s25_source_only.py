#!/usr/bin/env python3
"""Sprint 25 archive/source-only verifier. No configure, build, or EXE run."""
from pathlib import Path
import hashlib
import sys
from verify_s24_source_only import UI_SHA256
from verify_s21_source_only import verify

ROOT=Path(__file__).resolve().parents[1]
REQUIRED=[
 'src/core/ArticulatedPathNarrowPhase.h',
 'src/core/ArticulatedExactSceneAdapter.h',
 'src/core/ArticulatedExactSceneAdapter.cpp',
 'src/core/PersistentTopologyRevisionLedger.h',
 'src/core/DrawingFabricationTrace.h',
 'src/core/DrawingFabricationSceneAdapter.h',
 'src/core/DrawingFabricationSceneAdapter.cpp',
 'src/core/AssemblyConfigurationSafetyMatrix.h',
 'src/core/DocumentRecoveryCheckpointPolicy.h',
 'src/core/DocumentRecoveryCheckpoint.h',
 'src/core/DocumentRecoveryCheckpoint.cpp',
 'tests/sprint25_complex_stress_portable_tests.cpp',
 'docs/SPRINT25_FRONTEND_REDESIGN_PLAN.md',
 'SPRINT25_CONTINUE_HERE.md',
]
FORBIDDEN_COMPONENTS=(
 'pywinauto','uiautomation','ui_automation',
 'run_sprint18_engineering_windows','run_sprint17',
 'sprint18_ui_scenarios','/ui_automation/',
)
FORBIDDEN_SUFFIX={'.exe','.dll','.obj','.o','.pyc','.pdb','.lib'}

def main():
    count=verify(ROOT)
    ui={p.name:p for p in (ROOT/'src/ui').iterdir() if p.is_file()}
    if set(ui)!=set(UI_SHA256):raise RuntimeError('Protected UI source file count changed')
    for name,path in ui.items():
        if hashlib.sha256(path.read_bytes()).hexdigest()!=UI_SHA256[name]:
            raise RuntimeError('Sprint 18 UI source hash changed: '+name)
    for rel in REQUIRED:
        if not (ROOT/rel).is_file():raise RuntimeError('Missing Sprint25 source: '+rel)
    for p in ROOT.rglob('*'):
        if not p.is_file():continue
        rel=p.relative_to(ROOT).as_posix().lower()
        if p.suffix.lower() in FORBIDDEN_SUFFIX or any(marker in rel for marker in FORBIDDEN_COMPONENTS):
            raise RuntimeError('Forbidden UI automation / binary artifact: '+rel)
    print(f'PASS: Sprint25 {count} tracked files, 13 unchanged UI files, no GUI automation or binary')

if __name__=='__main__':
    try:main()
    except Exception as exc:print('FAIL:',exc,file=sys.stderr);sys.exit(1)
