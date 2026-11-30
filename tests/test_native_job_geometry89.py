import base64, importlib.util, sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
import test_native_job88
from verify_native_job_geometry89 import audit_geometry

@unittest.skipUnless(importlib.util.find_spec('OCP'), 'independent OCP dependency unavailable')
class GeometryTests(unittest.TestCase):
    def setUp(self):
        # Use the inherited synthetic receipt setup, without inheriting its test cases.
        self.fixture=test_native_job88.BundleTest();self.fixture.setUp();self.addCleanup(self.fixture.doCleanups)
        self.f=self.fixture
    def shapes(self,shift=0,volume=19900):
        from OCP.gp import gp_Pnt
        from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox
        from OCP.BRepTools import BRepTools
        for i,(x,w) in enumerate(((0,50),(shift,volume/400))):
            shape=BRepPrimAPI_MakeBox(gp_Pnt(x,0,-10),w,40,10).Shape();path=self.f.root/'temp.brep'
            self.assertTrue(BRepTools.Write_s(shape,str(path)))
            self.f.scene['parts'][i]['brep']=base64.b64encode(path.read_bytes()).decode();path.unlink()
        self.f.write()
    def test_actual_geometry(self):
        self.shapes();report=audit_geometry(self.f.root)
        self.assertEqual(report['status'],'GEOMETRY_CONSISTENT_UNISSUED');self.assertEqual(len(report['stages']),2)
        self.assertAlmostEqual(report['stages'][1]['actual_mm3'],19900);self.assertAlmostEqual(report['stages'][1]['added_outside_prior_mm3'],0)
    def test_false_volume(self):
        self.shapes(volume=19800)
        with self.assertRaisesRegex(ValueError,'volume differs'):audit_geometry(self.f.root)
    def test_same_volume_shifted(self):
        self.shapes(shift=1)
        with self.assertRaisesRegex(ValueError,'adds material'):audit_geometry(self.f.root)
    def test_fake_brep(self):
        with self.assertRaises(Exception):audit_geometry(self.f.root)
if __name__=='__main__':unittest.main()
