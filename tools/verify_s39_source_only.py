#!/usr/bin/env python3
"""Cumulative source integrity and contracts only; no native app compilation."""
import subprocess,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    subprocess.run([sys.executable,'-B',str(ROOT/'tools/verify_s38_source_only.py')],check=True)
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint39_engineering_workflows.py')],check=True)
    print('PASS Sprint39 source integration; 130 historical native CTest names preserved; native app pending')
