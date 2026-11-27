#!/usr/bin/env python3
"""Sprint 34 source gate. Preserves the S33 manifest and UI contract checks."""
import subprocess
import sys
from pathlib import Path
from verify_s33_source_only import main as verify_baseline_contract
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
    verify_baseline_contract()
    subprocess.run([sys.executable,'-B',str(ROOT/'tests/test_sprint34_industrial_assembly.py')],check=True)
    print('PASS: Sprint34 industrial assembly source contract. Native compilation and UI acceptance pending.')
