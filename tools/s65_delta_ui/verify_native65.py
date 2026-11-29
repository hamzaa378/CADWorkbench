"""Verify exact source CTest registration, discovery and completed JUnit inventory."""
import argparse,re,sys,xml.etree.ElementTree as ET
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'/'s51_delta_ui'))
from verify_ctest import validate

def verify(source,discovery,junit):
    registered=re.findall(r'^\s*add_test\(\s*NAME\s+(\S+)',source.read_text(encoding='utf-8'),re.M)
    raw=discovery.read_bytes();text=raw.decode('utf-16' if raw.startswith((b'\xff\xfe',b'\xfe\xff')) else 'utf-8-sig')
    discovered=re.findall(r'^\s*Test\s+#\d+:\s*(\S+)\s*$',text,re.M)
    if len(registered)!=130 or len(set(registered))!=130 or len(discovered)!=130 or set(discovered)!=set(registered):raise ValueError('Source/discovery inventory mismatch')
    validate(junit,130)
    names=[c.get('name') for c in ET.parse(junit).getroot().iter('testcase')]
    if set(names)!=set(registered):raise ValueError('JUnit/source/discovery names differ')
    return len(names)

if __name__=='__main__':
    ap=argparse.ArgumentParser();ap.add_argument('discovery',type=Path);ap.add_argument('junit',type=Path);ap.add_argument('--source',type=Path,default=ROOT/'CMakeLists.txt');a=ap.parse_args()
    try:print('PASS: '+str(verify(a.source,a.discovery,a.junit))+' exact registered, discovered and passing native CTests')
    except Exception as e:print('FAIL: '+str(e),file=sys.stderr);raise SystemExit(1)
