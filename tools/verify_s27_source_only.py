#!/usr/bin/env python3
"""Sprint27 read-only audit of full source zip; no CMake build or GUI access."""
from pathlib import Path
import re
from verify_s21_source_only import verify
from verify_s24_source_only import UI_SHA256
import hashlib
ROOT=Path(__file__).resolve().parents[1]
REQUIRED=(
 'src/core/SketchTopologyRevisionPolicy.h',
 'src/core/SketchBatchReviewPolicy.h',
 'src/core/ReviewedSketchBatch.h',
 'src/core/ReviewedSketchBatch.cpp',
 'src/core/SketchDimensionBatch.h',
 'src/core/SketchDimensionBatch.cpp',
 'tests/sketch_topology_revision_portable_tests.cpp',
 'tests/sketch_batch_review_portable_tests.cpp',
 'tests/test_sprint27_sketch_rebuild_contracts.py',
 'SPRINT27_CONTINUE_HERE.md',
)
BAD_EXT={'.exe','.dll','.obj','.pch','.pdb','.lib','.pyc'}
BAD_NAMES=('pywinauto','uiautomation','ui_automation','run_sprint18_engineering_windows','sprint18_ui_scenarios')

def main():
    count=verify(ROOT)
    missing=[p for p in REQUIRED if not (ROOT/p).is_file()]
    if missing:raise RuntimeError('Missing new Sprint27 source files: '+', '.join(missing))
    actual={p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in (ROOT/'src/ui').iterdir() if p.is_file()}
    if actual!=UI_SHA256:raise RuntimeError('Last UI-updated source has changed')
    for path in ROOT.rglob('*'):
        if not path.is_file():continue
        rel=path.relative_to(ROOT).as_posix().lower()
        if path.suffix.lower() in BAD_EXT or any(fragment in rel for fragment in BAD_NAMES):
            raise RuntimeError('Disallowed binary/automation file: '+rel)
    cmake=(ROOT/'CMakeLists.txt').read_text()
    count_tests=len(re.findall(r'add_test\s*\(\s*NAME\s+[A-Za-z0-9_]+',cmake))
    if count_tests!=130:raise RuntimeError('Native CTest registration count changed: '+str(count_tests))
    print(f'PASS: Sprint27 {count} tracked source files, 13 UI files unchanged, 130 native CTests registered, no automation/binaries')

if __name__=='__main__':main()
