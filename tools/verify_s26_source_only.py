#!/usr/bin/env python3
"""Sprint 26 source-only snapshot audit; no compile or desktop access."""
from pathlib import Path
import hashlib
from verify_s21_source_only import verify
from verify_s24_source_only import UI_SHA256

ROOT=Path(__file__).resolve().parents[1]
NEW=(
 'src/core/FeatureEditSessionPolicy.h',
 'src/core/FeatureEditReviewSession.h',
 'src/core/FeatureEditReviewSession.cpp',
 'src/core/CompleteAssemblyMotionPolicy.h',
 'src/core/CompleteAssemblyMotionReview.h',
 'src/core/CompleteAssemblyMotionReview.cpp',
 'src/core/RecoveryRestorePolicy.h',
 'src/core/RecoveryRestore.h',
 'src/core/RecoveryRestore.cpp',
 'tests/feature_edit_session_policy_portable_tests.cpp',
 'tests/complete_assembly_motion_policy_portable_tests.cpp',
 'tests/recovery_restore_policy_portable_tests.cpp',
 'tests/test_sprint26_integration_contracts.py',
 'SPRINT26_CONTINUE_HERE.md',
)
FORBIDDEN=('pywinauto','uiautomation','ui_automation','run_sprint18_engineering_windows',
           'sprint18_ui_scenarios','/ui_automation/')
BAD={'.exe','.dll','.obj','.o','.pch','.pdb','.lib','.pyc'}

def main():
    count=verify(ROOT)
    for rel in NEW:
        if not (ROOT/rel).is_file():raise RuntimeError('Missing Sprint26 source: '+rel)
    actual={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (ROOT/'src/ui').iterdir() if p.is_file()}
    if actual!=UI_SHA256:raise RuntimeError('Last UI-updated source modified')
    for p in ROOT.rglob('*'):
        if not p.is_file():continue
        rel=p.relative_to(ROOT).as_posix().lower()
        if p.suffix.lower() in BAD or any(s in rel for s in FORBIDDEN):
            raise RuntimeError('Disallowed automation or compiled artifact: '+rel)
    print(f'PASS: Sprint 26 source-only, {count} tracked files, UI provenance intact, no automation or exe')

if __name__=='__main__':main()
