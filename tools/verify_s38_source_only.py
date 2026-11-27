#!/usr/bin/env python3
"""Cumulative source-only gate; native app and UI tests not performed."""
import subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',str(ROOT/'tools/verify_s37_source_only.py')],check=True)
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint38_industrial_robot.py')],check=True)
    print('PASS Sprint38 source integration; 130 historical native CTest names preserved; native app pending')
