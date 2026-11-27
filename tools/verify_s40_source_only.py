#!/usr/bin/env python3
"""Cumulative source integrity and source contracts, not a native app build."""
import subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',str(ROOT/'tools/verify_s39_source_only.py')],check=True)
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint40_bridge_workflows.py')],check=True)
    print('PASS Sprint40 source integration; 130 historical native CTest names preserved; native app pending')
