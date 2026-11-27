#!/usr/bin/env python3
"""Read-only Sprint22 source identity check. Does not compile or launch a program."""
import argparse
import sys
sys.dont_write_bytecode=True
import hashlib
from pathlib import Path
from verify_s21_source_only import verify

EXPECTED_SUITE='c59cb0d0e3a0bc9d3882975d3470b423f5ba38b3c78c5470f6cd6f7f71a584b5'
REQUIRED=[
 'SPRINT22_CONTINUE_HERE.md',
 'src/core/DetachedFeatureArtifactBuild.h',
 'src/core/DetachedOcctFeatureRebuild.h',
 'src/core/DetachedOcctFeatureRebuild.cpp',
 'src/core/ArticulatedMotionSafetyGate.h',
 'src/core/ArticulatedMotionSceneAdapter.cpp',
 'src/core/ManufacturingReleaseReview.h',
 'src/core/ManufacturingReleaseSceneAdapter.cpp',
 'tests/sprint22_engineering_stress_portable_tests.cpp',
 'tests/test_sprint22_integrated_engineering.py',
]

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
    args=p.parse_args();root=args.root.resolve()
    count=verify(root)
    for name in REQUIRED:
        if not (root/name).is_file():raise SystemExit('Sprint 22 missing required file: '+name)
    suite=root/'automation/sprint18_160_engineering_scenarios.json'
    if hashlib.sha256(suite.read_bytes()).hexdigest()!=EXPECTED_SUITE:
        raise SystemExit('Corrected Sprint18 suite revision mismatch')
    cmake=(root/'CMakeLists.txt').read_text(encoding='utf-8')
    for path in ('DetachedOcctFeatureRebuild.cpp','ArticulatedMotionSceneAdapter.cpp',
                 'ManufacturingReleaseSceneAdapter.cpp'):
        if 'src/core/'+path not in cmake:
            raise SystemExit('Unregistered Sprint22 native adapter: '+path)
    print('PASS: corrected Sprint18 suite, native adapters registered; 130 native registrations are still a separate check')
    print(f'PASS: Sprint22 read-only source verification; {count} tracked files')

if __name__=='__main__':main()
