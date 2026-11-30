import argparse,collections,json,tempfile,unittest,zipfile
from pathlib import Path
from retry_d90_hf1 import *
import merge_d90_hf1 as merger
class Tests(unittest.TestCase):
    def test_profile(self):
        self.assertEqual(rectangular_state(list(FIELDS.items())),FIELDS)
        self.assertIsNone(rectangular_state([(n,not v) for n,v in FIELDS.items()]))
        self.assertIsNone(rectangular_state(list(FIELDS.items())+[next(iter(FIELDS.items()))]))
        self.assertIsNone(rectangular_state(list(FIELDS.items())[:2]))
    def test_points(self):
        for a in range(3):
            pts=[click_point((10,20,210,120),i,a) for i in range(3)]
            self.assertEqual(len(set(pts)),3);self.assertTrue(all(10<x<210 and 20<y<120 for x,y in pts))
        with self.assertRaises(ValueError):click_point((0,0,5,5),0,0)
    def test_dialog_classification(self):
        self.assertEqual(classify_datum(WARNING,0),'retry_selection');self.assertEqual(classify_datum('Primary plane A',1),'primary');self.assertEqual(classify_datum('Geometry failed',0),'unexpected');self.assertEqual(classify_datum(WARNING,1),'unexpected')
    def test_original_and_merger(self):
        d=load(SOURCE);import merge_d90 as old
        rows,gate=old.load(BASE_PATH,SOURCE);self.assertEqual(len(rows),61);self.assertEqual(collections.Counter(x['status'] for x in rows),{'PASS':59,'BLOCKED':2})
        with tempfile.TemporaryDirectory() as td:
            def make(name,wrong=False,omit=False):
                # Synthetic evidence only exercises merger logic, never published as acceptance.
                p=Path(td)/name;g=dict(gate);r={'schema':'cad-delta65-candidate-v1','sourceManifestSha256':MANIFEST,'executableSha256':'wrong' if wrong else EXE,'runnerSha256':sha(Path(__file__).with_name('retry_d90_hf1.py')),'selected':list(TARGETS),'planned_inventory':list(d.CASES),'formal_approval':False,'results':[{'id':x,'status':'PASS'} for x in TARGETS],'counts':{'PASS':2}}
                with zipfile.ZipFile(p,'w') as z:
                    z.writestr('test/report.json',json.dumps(r));z.writestr('test/native_gate.json',json.dumps(g))
                    for ident,files in [(TARGETS[0],['final.png','rectangular_profile_readback.txt','review_bundle/job.json','review_bundle/receipt.json','review_bundle/stock_stages.cadscene','stock_reopened.cadscene']),(TARGETS[1],['final.png','datum.json','datum_source.cadscene','datum_unchanged.cadscene'])]:
                        for f in files:
                            if not (omit and f=='datum.json'):z.writestr('test/'+ident+'/'+f,'synthetic self-test only')
                return p
            self.assertTrue(merger.merge(BASE_PATH,make('good.zip'),SOURCE)['complete_pass'])
            for p in [make('wrong.zip',wrong=True),make('missing.zip',omit=True)]:
                with self.assertRaises(ValueError):merger.merge(BASE_PATH,p,SOURCE)
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--source',type=Path,required=True);a.add_argument('--base',type=Path,required=True);v=a.parse_args();SOURCE=v.source;BASE_PATH=v.base;unittest.main(argv=[sys.argv[0]])
