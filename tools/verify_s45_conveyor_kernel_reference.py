#!/usr/bin/env python3
"""Independent OCP replay of C++ generated support-frame paths; not native CADWorkbench execution."""
import argparse, shutil, subprocess, tempfile
from pathlib import Path
from verify_s41_frame_kernel_reference import run
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--step',type=Path);a=p.parse_args()
    with tempfile.TemporaryDirectory() as td:
        exe=Path(td)/'conveyor'
        subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I'+str(ROOT/'src'),str(ROOT/'tests/conveyor_45_recipe_dump.cpp'),'-o',str(exe)],check=True)
        run(exe,[],a.step);run(exe,['alternate'],None)
