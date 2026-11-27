#!/usr/bin/env python3
"""Verify exact complete source, GUI isolation and Sprint33 capabilities.
This does not compile MSVC or launch GUI automation.
"""
import hashlib,re
from pathlib import Path
from verify_s33_ui_contract import run as check_ui
ROOT=Path(__file__).resolve().parents[1]
IGNORED={'SHA256SUMS.txt','SOURCE_MANIFEST_SHA256.txt'}
REQUIRED={
 'SPRINT33_CONTINUE_HERE.md','S33_NATIVE_INTEGRATION_AND_UI_GATE.md',
 'RUN_S33_WINDOWS_NATIVE_BUILD_AND_TEST.ps1',
 'tools/verify_s33_ui_contract.py','tools/verify_s33_source_only.py',
 'tests/test_sprint33_ui_contract.py','src/ui/MainWindow.cpp','src/ui/MainWindow.h',
}
BAD_EXT={'.exe','.dll','.pdb','.obj','.o','.lib','.pyc','.pyo','.pyd'}
BAD_NAMES=('pywinauto','uiautomation','ui_automation','sprint18_ui_scenarios',
           'run_sprint18_engineering_windows','/ui_automation/','ui_smoke_s33.py',
           'ui_acceptance_session.py','S33_UI_ACCEPTANCE_MATRIX.csv')
def main():
    observed={}
    for file in ROOT.rglob('*'):
        if not file.is_file():continue
        rel=file.relative_to(ROOT).as_posix()
        if rel in IGNORED:continue
        if file.suffix.lower() in BAD_EXT or any(token.lower() in rel.lower() for token in BAD_NAMES):
            raise RuntimeError('Forbidden GUI automation or generated executable: '+rel)
        observed[rel]=hashlib.sha256(file.read_bytes()).hexdigest()
    for rel in REQUIRED:
        if rel not in observed:raise RuntimeError('Missing Sprint33 source: '+rel)
    original=None
    for name in sorted(IGNORED):
        lines=(ROOT/name).read_text(encoding='utf-8').splitlines()
        parsed={}
        for line in lines:
            if not re.fullmatch('[0-9a-f]{64}  [^\\\r\n]+',line):
                raise RuntimeError('Invalid manifest record')
            digest,path=line.split('  ',1)
            if path in parsed or '..' in Path(path).parts or path.startswith('/'):
                raise RuntimeError('Invalid manifest path: '+path)
            parsed[path]=digest
        if original is not None and original!=parsed:raise RuntimeError('Manifest disagreement')
        original=parsed
    if observed!=original:
        missing=sorted(set(observed)^set(original))[:5]
        changed=sorted(p for p in observed.keys()&original.keys() if observed[p]!=original[p])[:5]
        raise RuntimeError('Manifest mismatch, missing='+str(missing)+' changed='+str(changed))
    check_ui()
    cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
    names=re.findall(r'(?m)^\s*add_test\(\s*NAME\s+(\S+)',cmake)
    baseline=(ROOT/'tests/BASELINE_130_NATIVE_CTEST_NAMES.txt').read_text().splitlines()
    if len(names)!=130 or len(set(names))!=130 or set(names)!=set(baseline):
        raise RuntimeError('Historical 130 CTest registrations changed')
    print(f'PASS: Sprint33 {len(observed)} tracked files and 130 native registrations; no binaries or UI automation; native build still required')
if __name__=='__main__':main()
