#!/usr/bin/env python3
"""Source-only Sprint 24 integrity and fixed UI provenance gate; no build."""
from pathlib import Path
import hashlib
import sys
from verify_s21_source_only import verify

ROOT=Path(__file__).resolve().parents[1]
# Exact source hashes inherited from the public-source Sprint 23 archive,
# which preserves the last UI-updated Sprint 18 source. This pins UI identity
# across later, *uncompiled* backend iterations, not native acceptance status.
UI_SHA256={
    'CadToolIcons.h':'8c2965de34a7c710991ca9c567743bac14bd2e2989fa6e7f927d2db023b987f0',
    'CadViewport.cpp':'cd6f6fffea8ec1bfb9d8ff71f9954ad31ccd112df16a5ff94b0207aa1349897c',
    'CadViewport.h':'bde07f661b54fdca3a2946cea35a66ef84681d6e91c27e85653e686ec8313992',
    'EngineeringWorkbenchDialog.cpp':'d51018fc6f6753ec5cd021fb5e5bb716e23ac85fe20eb02a3a5a0108eaf33312',
    'EngineeringWorkbenchDialog.h':'76aaee4d9fbe706d9040e0ba6abe81a37588344ab92441691e19dd8f296e6e5b',
    'GuidedStudyDialog.cpp':'01228529296b7a093237235bcacc4013eae5e7307be0e8104e39f2c4103bcdf5',
    'GuidedStudyDialog.h':'6b26940e74c7cb138a5d4b27fb6e331597db94a836acba5745a97d352a77ffd0',
    'MainWindow.cpp':'0ebde105254075297eac34d4329d50f2e5957e4830a0b2f28042033af263f47d',
    'MainWindow.h':'1706430906cd1924bf789885681cab2f330e3685594c3d1aed57587b373371ac',
    'SketchCanvasDialog.cpp':'a48d9b21d59b15404f8b6ab7c0907022813fc6ffb678aa5bcffb44ed05504e17',
    'SketchCanvasDialog.h':'9db7973b56d43eb23975be495faabafc9367f3229b9f6464076629b974e052bf',
    'WorkshopPlanningDialog.cpp':'af1d34eaebc1c08db860fabaebc5925804193fa48c163e38548be92bdb6d498e',
    'WorkshopPlanningDialog.h':'ff5eb38714769fa94294de6200f17f438d6719690aab715c891f754506e94364',
}
REQUIRED=(
    'src/core/RigidTransferNarrowPhase.h',
    'src/core/RigidTransferSceneAdapter.cpp',
    'src/core/RevisionEvidenceBinding.h',
    'src/core/ChangeReleasePreflight.h',
    'src/core/ChangeReleaseScenePreview.cpp',
    'tests/rigid_transfer_narrowphase_portable_tests.cpp',
    'tests/change_release_preflight_portable_tests.cpp',
    'SPRINT24_CONTINUE_HERE.md',
)
def main():
    verify(ROOT)
    files={p.name:p for p in (ROOT/'src/ui').iterdir() if p.is_file()}
    if set(files)!=set(UI_SHA256):
        raise RuntimeError('UI source inventory differs from pinned Sprint 18-derived UI')
    for name,path in files.items():
        if hashlib.sha256(path.read_bytes()).hexdigest()!=UI_SHA256[name]:
            raise RuntimeError('UI code changed unexpectedly: '+name)
    for rel in REQUIRED:
        if not (ROOT/rel).is_file():raise RuntimeError('Missing Sprint24 source: '+rel)
    for p in ROOT.rglob('*'):
        if p.is_dir():continue
        rel=p.relative_to(ROOT).as_posix().lower()
        if ('automation/' in rel or 'pywinauto' in rel or
            'run_sprint18_engineering_windows' in rel or
            'run_sprint17' in rel or
            'sprint18_ui_scenarios' in rel):
            raise RuntimeError('GUI automation artifact must not be in public source: '+rel)
    print('PASS: all 13 protected Sprint 18 UI source files unchanged')
    print('PASS: Sprint 24 exact transfer and paired-revision source present')
    print('PASS: no GUI automation scripts or compiled artifacts')
    return 0
if __name__=='__main__':
    try:sys.exit(main())
    except Exception as e:print('FAIL:',e,file=sys.stderr);sys.exit(1)
