#!/usr/bin/env python3
"""Verify cumulative source integrity, not native Windows compilation."""
import subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',str(ROOT/'tools/verify_s40_source_only.py')],check=True)
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint41_industrial_workflows.py')],check=True)
    print('PASS Sprint41 source integration; 130 historical native CTest names preserved; native and GUI gates pending')
