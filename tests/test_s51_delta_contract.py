"""Offline tests for the delta selection contract, native evidence gate and dialog safety."""
import json, sys, tempfile, unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(R/'tools/s51_delta_ui'))
import run_delta as d
from verify_ctest import validate
from windows_base import Failed, sha
class DeltaContract(unittest.TestCase):
    def test_partition(self):
        self.assertEqual(len(d.CASES),14)
        self.assertEqual(len(d.SMOKE),4)
        self.assertTrue(set(d.SMOKE)<=set(d.CASES))
        self.assertEqual(len(set(d.CASES)-set(d.SMOKE)),10)
        self.assertTrue(all(k.startswith(('D45','D46','D47','D48','D49','D50')) for k in d.CASES))
    def test_file_dialog_pin(self):
        # Runtime selection still requires actual Win32/UIA.
        self.assertIn("expected_hwnd=row['handle']",(R/'tools/s51_delta_ui/run_delta.py').read_text())
        self.assertIn("row['handle']!=expected_hwnd",(R/'tools/s51_delta_ui/windows_base.py').read_text())
    def test_junit(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'ctest.xml';p.write_text('<testsuite>'+''.join(f'<testcase name="t{i}" status="run"/>' for i in range(130))+'</testsuite>');self.assertEqual(validate(p),130)
            good=p.read_text()
            for bad in (good.replace('name="t129"','name="t0"'),good.replace('<testcase name="t129" status="run"/>',''),good.replace('name="t129" status="run"/>','name="t129" status="notrun"><skipped/></testcase>'),good.replace('name="t129" status="run"/>','name="t129" status="fail"><failure/></testcase>')):
                p.write_text(bad)
                with self.assertRaises(ValueError):validate(p)
    def test_gate_tamper(self):
        with tempfile.TemporaryDirectory() as t:
            root=Path(t);source=root/'source';source.mkdir();m=source/'SHA256SUMS.txt';m.write_text('source');build=root/'build';(build/'Release').mkdir(parents=True);(build/'verification').mkdir();runtime=root/'runtime';runtime.mkdir();plugin=root/'plugins';(plugin/'platforms').mkdir(parents=True);(plugin/'platforms/qwindows.dll').write_bytes(b'fixture');exe=build/'Release/CADWorkbench.exe';exe.write_bytes(b'fixture')
            gate=build/'verification/gate.json';data={'schema':'cadworkbench-github-native-build-v1','ctestCount':130,'nativeConfigure':'PASS','nativeBuild':'PASS','nativeCTest':'PASS','executable':str(exe),'sourceManifestSha256':sha(m),'executableSha256':sha(exe),'runtimeBin':str(runtime),'qtPluginPath':str(plugin)};gate.write_text(json.dumps(data));self.assertEqual(d.gate(gate,source)[1],exe)
            exe.write_bytes(b'changed')
            with self.assertRaises(Failed):d.gate(gate,source)
            exe.write_bytes(b'fixture');m.write_text('changed')
            with self.assertRaises(Failed):d.gate(gate,source)
    def test_build_scope(self):
        s=(R/'RUN_S51_WINDOWS_GATE.ps1').read_text()
        for token in ('CADWorkbench_S41_NativeBuild','-UiOnly',"@('--smoke')","@('--remaining')",'Compress-Archive','-ExistingDependencyPrefix'):
            self.assertIn(token,s)
        self.assertIn('verify_ctest.py',(R/'BUILD_WINDOWS.ps1').read_text())
if __name__=='__main__':unittest.main()
