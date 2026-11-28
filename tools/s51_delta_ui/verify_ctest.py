"""Reject partial/duplicate/skipped/failed CTest JUnit records."""
import sys
from pathlib import Path
import xml.etree.ElementTree as ET

def validate(path, expected=130):
    root=ET.parse(path).getroot()
    cases=list(root.iter('testcase'))
    names=[c.get('name') for c in cases]
    if len(cases)!=expected or not all(names) or len(set(names))!=expected:
        raise ValueError('CTest JUnit inventory differs')
    for c in cases:
        if any(c.find(t) is not None for t in ('failure','error','skipped')) or c.get('status','run').casefold() not in ('run','passed','pass') or c.get('result','completed').casefold() not in ('completed','passed','pass'):
            raise ValueError('Nonpassing CTest: '+str(c.get('name')))
    return len(cases)
if __name__=='__main__':
    try: print('PASS: '+str(validate(Path(sys.argv[1])))+' distinct completed CTest records')
    except Exception as exc: print('FAIL: '+str(exc),file=sys.stderr);raise SystemExit(1)
