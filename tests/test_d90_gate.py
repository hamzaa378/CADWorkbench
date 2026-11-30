import collections,json,subprocess,sys,tempfile,unittest,zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools/s65_delta_ui'))
import fixtures_d90 as fx
import run_mega_d90 as d
import merge_d90 as merger
class Gate90(unittest.TestCase):
    def test_inventory(self):
        self.assertEqual(len(d.CASES),61);self.assertEqual(len(d.NEW),8);self.assertEqual(set(d.CASES)-set(d.NEW),set(d.c.CASES));self.assertEqual(len(d.c.CASES),53)
        for args,expected in [([],list(d.CASES)),(['--only','D90_rectangular_pocket'],['D90_rectangular_pocket'])]:
            result=subprocess.run([sys.executable,'-B',str(ROOT/'tools/s65_delta_ui/run_mega_d90.py'),'--plan-only',*args],check=True,capture_output=True,text=True)
            plan=json.loads(result.stdout);self.assertFalse(plan['native_ui_run']);self.assertEqual(plan['selected'],expected)
    def test_fixtures(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)/'fixtures';folder.mkdir();index=Path(tmp)/'index.json'
            for name,count in [('inspection.cadscene',1),('planar_pair.cadscene',3)]:
                parts=[{'id':str(i),'geometry_token':'token','brep':'synthetic-only','drawing_settings':{'sheet_id':'test'},'component_definition_id':'d'+str(i),'visible':i<2} for i in range(count)]
                (folder/name).write_text(json.dumps({'schema':'cadworkbench.scene.v24','parts':parts}))
            index.write_text(json.dumps(fx.inventory(folder)));digest=fx.sha(index);self.assertTrue(fx.validate(folder,index,digest));p=folder/'planar_pair.cadscene';p.write_text(p.read_text()+' ')
            with self.assertRaises(ValueError):fx.validate(folder,index,digest)
            p.unlink()
            with self.assertRaises(ValueError):fx.inventory(folder)
    def test_command_migration(self):
        ui=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text();self.assertIn('"Create pocket job..."',ui);self.assertNotIn('addButton("Create circular pocket job...',ui);self.assertIn('D90PocketProfile',ui);self.assertIn('pocket90::build',ui)
        self.assertIn('D90_circular_pocket',d.CASES);self.assertIn('D90_rough_finish',d.CASES);self.assertIn('D90_rectangular_pocket',d.CASES)
    def test_gate_hooks(self):
        cpp=(ROOT/'tests/cadcore_tests.cpp').read_text();build=(ROOT/'BUILD_MEGA_D90_NATIVE.ps1').read_text();wrapper=(ROOT/'RUN_MEGA_D90_WINDOWS_GATE.ps1').read_text()
        for name in ('inspection.cadscene','planar_pair.cadscene','CADWORKBENCH_D90_FIXTURE_DIR'):self.assertIn(name,cpp)
        for key in ('megaDIntegration=90','d90FixtureIndexSha256','CADWORKBENCH_D90_FIXTURE_DIR','CADWorkbench_MegaC_C83_NativeBuild_20261129_222831','--output-junit'):self.assertIn(key,build)
        self.assertIn('test_d90_gate.py',wrapper);self.assertIn('run_mega_d90.py',wrapper);self.assertNotIn('ResumeFailedBuild',wrapper)
    def test_merger(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);src=root/'source';(src/'tools/s65_delta_ui').mkdir(parents=True);(src/'SHA256SUMS.txt').write_text('synthetic only');(src/'tools/s65_delta_ui/run_mega_d90.py').write_text('synthetic only');ids=list(d.CASES)
            gate={'megaCIntegration':83,'megaDIntegration':90,'d90FixtureIndexSha256':'synthetic-fixture','ctestCount':130,'nativeConfigure':'PASS','nativeBuild':'PASS','nativeCTest':'PASS','sourceManifestSha256':fx.sha(src/'SHA256SUMS.txt'),'executableSha256':'synthetic-exe'}
            def make(name,selected,blocked=(),**override):
                g=dict(gate,**override);rows=[{'id':i,'status':'BLOCKED' if i in blocked else 'PASS'} for i in selected];report={'schema':'cad-delta65-candidate-v1','runnerSha256':fx.sha(src/'tools/s65_delta_ui/run_mega_d90.py'),'sourceManifestSha256':g['sourceManifestSha256'],'executableSha256':g['executableSha256'],'planned_inventory':ids,'selected':selected,'results':rows,'counts':dict(collections.Counter(x['status'] for x in rows))};p=root/name
                with zipfile.ZipFile(p,'w') as z:
                    z.writestr('run/report.json',json.dumps(report));z.writestr('run/native_gate.json',json.dumps(g))
                    for row in rows:
                        if row['status']=='PASS':z.writestr('run/'+row['id']+'/final.png','synthetic only')
                return p
            base=make('base.zip',ids,[ids[-1]]);retry=make('retry.zip',[ids[-1]]);self.assertFalse(merger.merge([base],src)['complete_pass']);self.assertTrue(merger.merge([base,retry],src)['complete_pass'])
            for other in [make('wrong.zip',[ids[-1]],executableSha256='wrong'),make('old.zip',[ids[-1]],executableSha256=d.PROTECTED),make('already.zip',[ids[0]]),make('wronggate.zip',[ids[-1]],megaDIntegration=89)]:
                with self.assertRaises(ValueError):merger.merge([base,other],src)
if __name__=='__main__':unittest.main()
