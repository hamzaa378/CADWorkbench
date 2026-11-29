import json,sys,tempfile,unittest,subprocess
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'/'s65_delta_ui'))
import fixtures_ab77 as f
class FinalGateTests(unittest.TestCase):
    def fixture(self,root):
        # Synthetic metadata is used ONLY to test the inventory validator.
        # Never used by the real UI runner or packaged as native evidence.
        for name,count in f.NAMES.items():
            parts=[{'id':str(i),'brep':'test-only','geometry_token':'t'} for i in range(count)]
            d={'schema':'cadworkbench.scene.v24','parts':parts}
            m={'count':count}
            if name=='indexed_boundary':m['indices']='1,2,3,4'
            if name=='nested_tree':m['root']='0'
            if name=='live_cylinder':m.update(parent_face=1,child_face=1);d['live_articulated_mates']={'joints':[{}]}
            if name=='linked_motion':m['end']=2;d['motion_links_64']={'test':1}
            (root/(name+'.cadscene')).write_text(json.dumps(d));(root/(name+'.json')).write_text(json.dumps(m))
    def test_fixture_hash_and_tamper(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/'fixtures';root.mkdir();self.fixture(root);idx=Path(tmp)/'index.json';idx.write_text(json.dumps(f.inventory(root)));digest=f.sha(idx)
            self.assertTrue(f.validate(root,idx,digest));p=root/'nested_tree.json';p.write_text(p.read_text()+' ')
            with self.assertRaises(ValueError):f.validate(root,idx,digest)
    def test_missing_or_wrong_fixture(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);self.fixture(root);(root/'linked_motion.json').unlink()
            with self.assertRaises(ValueError):f.inventory(root)
    def test_plan_and_phase_partition(self):
        p=ROOT/'tools/s65_delta_ui/run_ab_final77.py'
        def run(*args):return json.loads(subprocess.check_output([sys.executable,'-B',str(p),'--plan-only',*args],text=True))
        full,smoke,remaining=run(),run('--smoke'),run('--remaining');self.assertFalse(full['native_ui_run']);self.assertEqual(len(full['selected']),44);self.assertFalse(set(smoke['selected'])&set(remaining['selected']));self.assertEqual(set(full['selected']),set(smoke['selected'])|set(remaining['selected']));self.assertIn('D64_boundary_patch',full['selected']);self.assertEqual(run('--only','AB77_indexed_boundary')['selected'],['AB77_indexed_boundary'])
    def test_protected_build_and_original_ui_harness(self):
        for name in ('RUN_AB_FINAL_WINDOWS_GATE.ps1','BUILD_AB_FINAL_NATIVE.ps1'):
            text=(ROOT/name).read_text();self.assertIn('CADWorkbench_S65_HF1_NativeBuild',text);self.assertIn('CADWorkbench_MegaAB_Final_NativeBuild',text)
        runner=(ROOT/'RUN_AB_FINAL_WINDOWS_GATE.ps1').read_text();self.assertIn("Run-Delta 'all' @()",runner);self.assertIn('-UiOnly',runner);self.assertIn('test_s65_hf1_ui.py',runner)
if __name__=='__main__':unittest.main()
