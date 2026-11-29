import json,sys,tempfile,unittest,subprocess,zipfile,collections
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools/s65_delta_ui'))
import fixtures_c83 as fx
import run_mega_c83 as c
import merge_c83 as merger
class Integration83(unittest.TestCase):
    def test_exact_plan(self):
        self.assertEqual(len(c.CASES),53);self.assertEqual(len(c.NEW),9)
        self.assertEqual(set(c.CASES)-set(c.NEW),set(c.ab.BASE)|set(c.ab.INHERITED)|set(c.ab.NEW))
        for args,expected in [([],set(c.CASES)),(['--smoke'],set(c.SMOKE)),(['--remaining'],set(c.CASES)-set(c.SMOKE)),(['--only','C83_linked_slots'],{'C83_linked_slots'})]:
            p=subprocess.run([sys.executable,'-B',str(ROOT/'tools/s65_delta_ui/run_mega_c83.py'),'--plan-only',*args],capture_output=True,text=True,check=True)
            d=json.loads(p.stdout);self.assertFalse(d['native_ui_run']);self.assertEqual(set(d['selected']),expected)
    def test_fixture_tamper(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder=Path(tmp)/'fixtures';folder.mkdir();index=Path(tmp)/'index.json'
            for n,count in fx.NAMES.items():
                parts=[{'id':str(i),'geometry_token':'token','brep':'fake-test-only','body_type':'surface' if n=='seam_pair' else 'solid','shape_feature_tree':{'nodes':[{'operation':'Variable-radius edge fillet'}]}} for i in range(count)]
                (folder/(n+'.cadscene')).write_text(json.dumps({'schema':'cadworkbench.scene.v24','units':'mm','parts':parts}))
            index.write_text(json.dumps(fx.inventory(folder)));digest=fx.sha(index);self.assertTrue(fx.validate(folder,index,digest))
            p=folder/'comparison.cadscene';p.write_text(p.read_text()+' ')
            with self.assertRaises(ValueError):fx.validate(folder,index,digest)
            p.unlink()
            with self.assertRaises(ValueError):fx.inventory(folder)
    def test_native_hooks_and_guard(self):
        cpp=(ROOT/'tests/cadcore_tests.cpp').read_text();build=(ROOT/'BUILD_MEGA_C83_NATIVE.ps1').read_text();gate=(ROOT/'RUN_MEGA_C83_WINDOWS_GATE.ps1').read_text()
        for n in fx.NAMES:self.assertIn('"'+n+'"',cpp)
        for k in ('CADWORKBENCH_C83_FIXTURE_DIR','c83FixtureIndexSha256','megaCIntegration=83','130','--output-junit','verification'):self.assertIn(k,build)
        self.assertIn('CADWorkbench_MegaAB_Final_NativeBuild_20261129_140656',build);self.assertIn('run_mega_c83.py',gate);self.assertNotIn('ResumeFailedBuild',gate)
    def test_preflight_before_commit(self):
        s=(ROOT/'src/core/SceneDocument.cpp').read_text().split('bool SceneDocument::previewFoldedSheetMetalEdit(',1)[1].split('bool SceneDocument::auditFoldedSheetRefoldGeometry(',1)[0]
        self.assertLess(s.index('rebuildPerforatedSheet80(proposed'),s.index('*solidVolumeMm3=volume'));self.assertNotIn('checkpoint();',s)
    def test_hf3_preserved(self):
        self.assertEqual(len(c.recovery.PROFILES),7);self.assertEqual(c.recovery.surface_label({'name':'QA boundary face','body_type':'surface'}),'QA boundary face — Surface')
        self.assertEqual(c.recovery.classify_boundary('Select 3–16 edges forming one closed boundary'),'retry_selection')
    def test_dxf_and_receipt(self):
        with tempfile.TemporaryDirectory() as tmp:
            p=Path(tmp)/'a.dxf';p.write_text('0\nLINE\n0\nARC\n0\nCIRCLE\n');self.assertEqual(c.dxf_types(p),['LINE','ARC','CIRCLE'])
        source={'id':'s','geometry_token':'t'};parts=[source]+[{'id':str(i),'geometry_token':str(i),'linked_folded_flat_blank':{'type':'perforated-sheet-v3','source_id':'s','source_token':'t','recipe':{'role':i,'output_token':str(i),'rows':[[1,16,12,4,8,30],[2,12,12,4]]}}} for i in range(2)]
        self.assertEqual(len(c.linked_receipts(parts,source)),2);parts[1]['linked_folded_flat_blank']['source_token']='bad'
        with self.assertRaises(c.w.Failed):c.linked_receipts(parts,source)
    def test_merger_nonpassing_and_identity(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp);src=root/'source';(src/'tools/s65_delta_ui').mkdir(parents=True)
            (src/'SHA256SUMS.txt').write_text('synthetic fixture only');(src/'tools/s65_delta_ui/run_mega_c83.py').write_text('synthetic runner only')
            ids=list(c.CASES);gate={'megaCIntegration':83,'ctestCount':130,'nativeConfigure':'PASS','nativeBuild':'PASS','nativeCTest':'PASS','sourceManifestSha256':fx.sha(src/'SHA256SUMS.txt'),'executableSha256':'synthetic-exe'}
            def make(name,selected,blocked=(),override=None):
                g=dict(gate,**(override or {}));rows=[{'id':i,'status':'BLOCKED' if i in blocked else 'PASS'} for i in selected]
                report={'schema':'cad-delta65-candidate-v1','runnerSha256':fx.sha(src/'tools/s65_delta_ui/run_mega_c83.py'),'sourceManifestSha256':g['sourceManifestSha256'],'executableSha256':g['executableSha256'],'planned_inventory':ids,'selected':selected,'results':rows,'counts':dict(collections.Counter(x['status'] for x in rows))}
                p=root/name
                with zipfile.ZipFile(p,'w') as z:
                    z.writestr('run/report.json',json.dumps(report));z.writestr('run/native_gate.json',json.dumps(g))
                    for row in rows:
                        if row['status']=='PASS':z.writestr('run/'+row['id']+'/final.png','synthetic screenshot')
                return p
            base=make('base.zip',ids,[ids[-1]]);retry=make('retry.zip',[ids[-1]])
            self.assertFalse(merger.merge([base],src)['complete_pass']);self.assertTrue(merger.merge([base,retry],src)['complete_pass'])
            with self.assertRaises(ValueError):merger.merge([base,make('wrong.zip',[ids[-1]],override={'executableSha256':'different'})],src)
            with self.assertRaises(ValueError):merger.merge([base,make('already.zip',[ids[0]])],src)
if __name__=='__main__':unittest.main()
