#!/usr/bin/env python3
"""Cumulative source gate; not a native or GUI execution."""
import subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',str(ROOT/'tools/verify_s36_source_only.py')],check=True)
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint37_cartesian_machine.py')],check=True)
    print('PASS Sprint37 source integration, original 130 CTest names preserved; native app pending')
