"""D84 job validation and independent kernel replay, no Windows UI claims."""
import hashlib
import importlib.util
import json
import math
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import manufacturing_job84 as job
HAS_OCP=importlib.util.find_spec('OCP') is not None

class ManufacturingJob84(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup);self.root=Path(self.tmp.name)
        shutil.copytree(ROOT/'examples/mega_d84_job',self.root/'inputs');self.path=self.root/'inputs/job.json';self.spec=json.loads(self.path.read_text());self.out=self.root/'output'
    def write(self):self.path.write_text(json.dumps(self.spec))
    def change_csv(self,i,transform):
        op=self.spec['operations'][i];p=self.path.parent/op['csv'];data=transform(p.read_bytes());p.write_bytes(data);op['sha256']=hashlib.sha256(data).hexdigest();self.write()
    def test_preflight_and_nominal_metrics(self):
        _,_,dims,ops=job.prepare(self.path);self.assertEqual(dims,(50,40,10));self.assertEqual(len(ops),2);self.assertEqual([len(x[2]) for x in ops],[2,2]);self.assertGreater(ops[0][3],0);self.assertGreater(ops[0][4],0)
    def test_csv_tamper(self):
        (self.path.parent/'rough_slot.csv').write_text('wrong');self.assertRaisesRegex(ValueError,'SHA256',job.prepare,self.path)
    def test_bad_fixture_crossing(self):
        self.spec['fixtures']=[{'lo':[19,9,-1],'hi':[21,11,0]}];self.write();self.assertRaisesRegex(ValueError,'Potential fixture contact',job.replay,self.path,self.out);self.assertFalse(self.out.exists())
    def test_future_fixture_checked_before_geometry(self):
        self.spec['fixtures']=[{'lo':[19,24,-1],'hi':[21,26,0]}];self.write();self.assertRaisesRegex(ValueError,'Potential fixture contact',job.replay,self.path,self.out);self.assertFalse(self.out.exists())
    def test_no_rapid_below_clearance(self):
        self.change_csv(0,lambda b:b.replace(b'FEED_XY,30,10,-2',b'RAPID_XY,30,10,-2'));self.assertRaisesRegex(ValueError,'Rapid below',job.prepare,self.path)
    def test_require_retract(self):
        self.change_csv(0,lambda b:b.split(b'RETRACT_Z')[0]);self.assertRaisesRegex(ValueError,'finish at clearance',job.prepare,self.path)
    def test_duplicate_id(self):
        self.spec['operations'][1]['id']=self.spec['operations'][0]['id'].upper();self.write();self.assertRaisesRegex(ValueError,'duplicate',job.prepare,self.path)
    def test_reject_path_escape(self):
        self.spec['operations'][0]['csv']='../rough_slot.csv';self.write();self.assertRaisesRegex(ValueError,'simple relative',job.prepare,self.path)
    def test_bad_stock_and_tool(self):
        self.spec['operations'][0]['max_depth']=10;self.write();self.assertRaisesRegex(ValueError,'retained base',job.prepare,self.path)
    def test_bad_status_and_nonfinite(self):
        self.change_csv(0,lambda b:b.replace(b'UNISSUED_NOMINAL',b'APPROVED'));self.assertRaisesRegex(ValueError,'status',job.prepare,self.path)
        self.change_csv(0,lambda b:b.replace(b'APPROVED',b'UNISSUED_NOMINAL').replace(b',10,10,5,',b',NaN,10,5,'));self.assertRaisesRegex(ValueError,'bounds',job.prepare,self.path)
    def test_closed_segment_contact(self):
        self.assertTrue(job.segment_box((-2,1,0),(2,1,0),(-1,-1,-1),(1,1,1)));self.assertFalse(job.segment_box((-2,1.1,0),(2,1.1,0),(-1,-1,-1),(1,1,1)))
    @unittest.skipUnless(HAS_OCP,'independent OCP bindings unavailable')
    def test_replay_geometry_snapshot_and_hash_chain(self):
        r=job.replay(self.path,self.out);expected=2*(math.pi*9+120);self.assertAlmostEqual(r['remaining_mm3'],20000-2*expected,places=6);self.assertEqual(len(r['operations']),2);self.assertEqual(r,job.verify(self.out));self.assertEqual(r['operations'][0]['output_stock_sha256'],r['operations'][1]['input_stock_sha256']);r2=job.replay(self.out/'job.json',self.root/'replayed');self.assertAlmostEqual(r2['remaining_mm3'],r['remaining_mm3'],places=7)
        from OCP.BRepTools import BRepTools
        from OCP.BRep import BRep_Builder
        from OCP.TopoDS import TopoDS_Shape
        from OCP.BRepCheck import BRepCheck_Analyzer
        from OCP.BRepGProp import BRepGProp
        from OCP.GProp import GProp_GProps
        s=TopoDS_Shape();self.assertTrue(BRepTools.Read_s(s,str(self.out/'stock_002.brep'),BRep_Builder()));self.assertTrue(BRepCheck_Analyzer(s).IsValid());p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);self.assertAlmostEqual(p.Mass(),r['remaining_mm3'],places=7)
        with self.assertRaisesRegex(ValueError,'new output'):job.replay(self.path,self.out)
        (self.out/'stock_002.brep').write_bytes(b'tamper');self.assertRaisesRegex(ValueError,'hash mismatch',job.verify,self.out)
    @unittest.skipUnless(HAS_OCP,'independent OCP bindings unavailable')
    def test_repeat_cut_rejected_no_partial_output(self):
        op=self.spec['operations'][1];op['csv']=self.spec['operations'][0]['csv'];op['sha256']=self.spec['operations'][0]['sha256'];self.write();self.assertRaisesRegex(ValueError,'no material',job.replay,self.path,self.out);self.assertFalse(self.out.exists())

if __name__=='__main__':unittest.main()
