import importlib.util,json,re,sys,tempfile,unittest,xml.etree.ElementTree as ET
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'/'s65_delta_ui'))
import run_delta65 as r
from verify_native65 import verify

class Gate65Tests(unittest.TestCase):
    def test_inventory(self):
        self.assertEqual(len(r.CASES),31);self.assertEqual(len(set(r.CASES)),31)
        self.assertTrue(all(callable(c) for c in r.CASES.values()))
        self.assertEqual(len(r.SMOKE),4);self.assertTrue(set(r.SMOKE)<=set(r.CASES))
        self.assertTrue(all(re.match(r'D(?:5[2-9]|6[0-4])_',x) for x in r.CASES))
        self.assertFalse(set(r.CASES)&set(r.old.CASES))
    def test_source_dialog_contracts(self):
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text();f=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text()
        for title in ('Publish reusable model package','Review shared model','Profile solid | result operation','Multi-loop sketch solid','Review tracked profile edit','Review external component transaction','Review blind fasteners','Review detached edge flange','Boundary patch','Reviewed rigid placement pattern','Explicit inner-loop correspondence','Choose shared design configuration'):
            self.assertIn('"'+title+'"',ui)
        for title in ('Save named configuration','Analyse root limits','Store project links','Load project links','Clear project links','Nominal external contour planner'):
            self.assertIn('"'+title+'"',f)
    def test_build_protection(self):
        code=(ROOT/'BUILD_S65_NATIVE.ps1').read_text();runner=(ROOT/'RUN_S65_WINDOWS_GATE.ps1').read_text()
        for value in ('CADWorkbench_S51_NativeBuild','CADWorkbench_S51_Source','CADWorkbench_S41_NativeBuild','verify_native65.py','sprint=65','Refusing to overwrite'):
            self.assertIn(value,code)
        self.assertIn('CADWorkbench_S65_NativeBuild',runner);self.assertIn('test_s65_delta.py',runner);self.assertNotIn('run_delta.py --gate',runner)
    def test_junit_inventory_and_mutations(self):
        source=ROOT/'CMakeLists.txt';names=re.findall(r'^\s*add_test\(\s*NAME\s+(\S+)',source.read_text(),re.M)
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp);d=p/'discovery.log';j=p/'ctest.xml';d.write_text('\n'.join(f'Test #{i+1}: {n}' for i,n in enumerate(names)))
            suite=ET.Element('testsuite');cases=[ET.SubElement(suite,'testcase',name=n,status='run',result='completed') for n in names];ET.ElementTree(suite).write(j)
            self.assertEqual(verify(source,d,j),130)
            d.write_text(d.read_text(),encoding='utf-16');self.assertEqual(verify(source,d,j),130);d.write_text(d.read_text(encoding='utf-16'))
            cases[0].set('name','wrong_name');ET.ElementTree(suite).write(j)
            with self.assertRaises(ValueError):verify(source,d,j)
            cases[0].set('name',names[0]);ET.SubElement(cases[0],'skipped');ET.ElementTree(suite).write(j)
            with self.assertRaises(ValueError):verify(source,d,j)
            cases[0].remove(cases[0][0]);ET.ElementTree(suite).write(j);d.write_text(d.read_text().replace(names[0],'wrong_name'))
            with self.assertRaises(ValueError):verify(source,d,j)
    def test_fixture_integrity(self):
        from fixtures65 import EXPECTED,inventory,validate,sha
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp)/'fixtures';d.mkdir();index=d.parent/'index.json'
            for name in EXPECTED:
                obj={'schema':'cadworkbench.scene.v24','parts':[{},{}]} if name.endswith('.cadscene') else {'schema':'cad-profile-recipe-60-v1'}
                (d/name).write_text(json.dumps(obj))
            index.write_text(json.dumps(inventory(d)));digest=sha(index);self.assertTrue(validate(d,index,digest))
            (d/'closed_sweep.json').write_text('{"schema":"cad-profile-recipe-60-v1","changed":true}')
            with self.assertRaises(ValueError):validate(d,index,digest)
            (d/'closed_sweep.json').unlink()
            with self.assertRaises(ValueError):inventory(d)
    def test_runner_requires_current_gate(self):
        text=(ROOT/'tools/s65_delta_ui/run_delta65.py').read_text();self.assertIn("data.get('sprint')==65",text);self.assertIn('Protected HF2 executable',text);self.assertIn('verify(source/',text);self.assertIn("'coverage_complete':False",text)
    def test_packages_checksum(self):
        import hashlib
        scene=b'{"parts":[]}';h={'schema':1,'name':'QA','author':'QA','version':'1','license':'test','bytes':len(scene),'sha256':hashlib.sha256(scene).hexdigest()}
        data=r.pkg.MAGIC+json.dumps(h).encode()+b'\n'+scene
        self.assertEqual(r.pkg.decode(data)[1],scene)
        with self.assertRaises(ValueError):r.pkg.decode(data[:-1]+b'x')

if __name__=='__main__':unittest.main()
