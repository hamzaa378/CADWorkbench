import sys, tempfile, unittest
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'tools'))
from preflight_major_build import check_ui_direct_includes

class HF2CompileRepair(unittest.TestCase):
    def test_current_direct_includes(self):
        self.assertEqual(check_ui_direct_includes(ROOT), [])

    def test_missing_includes_detected(self):
        with tempfile.TemporaryDirectory() as t:
            root=Path(t); p=root/'src/ui/MainWindow.cpp'; p.parent.mkdir(parents=True)
            p.write_text('void f(){ TopoDS_Vertex a; BRep_Tool::Pnt(a); }')
            self.assertEqual(len(check_ui_direct_includes(root)), 2)
            p.write_text('#include <BRep_Tool.hxx>\n'+p.read_text())
            self.assertEqual(len(check_ui_direct_includes(root)), 1)
            p.write_text('#include <TopoDS_Vertex.hxx>\n'+p.read_text())
            self.assertEqual(check_ui_direct_includes(root), [])

    def test_failed_gate_guard_retained(self):
        code=(ROOT/'BUILD_AB_FINAL_NATIVE.ps1').read_text()
        for token in ('546e714caf4f1e6b4ec47d507bdb3957a3ed3cf6bcf1aff54952ddcc0b300746',
                      'verification_before_HF2_', '-notin $allowedFailedManifests',
                      "$prior.nativeBuild -ne 'NOT_RUN'", "$prior.error -notmatch '^02_BUILD failed'",
                      'Unexpected existing application executable', 'CMAKE_HOME_DIRECTORY:INTERNAL='):
            self.assertIn(token, code)

if __name__=='__main__': unittest.main()
