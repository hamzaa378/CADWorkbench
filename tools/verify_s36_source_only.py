#!/usr/bin/env python3
"""Cumulative S36 source inventory + source integration checks, not native execution."""
import subprocess,sys
from pathlib import Path
from verify_s33_source_only import main as baseline
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    baseline()
    for test in ('test_sprint34_industrial_assembly.py','test_sprint35_industrial_shaft.py','test_sprint36_industrial_stage.py'):
        subprocess.run([sys.executable,'-B',str(ROOT/'tests'/test)],check=True)
    print('PASS: Sprint36 cumulative source integration. Native Windows build and actual UI tests pending.')
