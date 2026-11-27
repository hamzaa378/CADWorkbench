#!/usr/bin/env python3
"""Exact complete source gate plus S34 and S35 integration contracts."""
import subprocess,sys
from pathlib import Path
from verify_s33_source_only import main as baseline
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    baseline()
    for test in ('test_sprint34_industrial_assembly.py','test_sprint35_industrial_shaft.py'):
        subprocess.run([sys.executable,'-B',str(ROOT/'tests'/test)],check=True)
    print('PASS: Sprint35 source integration. Windows native build and UI pending.')
