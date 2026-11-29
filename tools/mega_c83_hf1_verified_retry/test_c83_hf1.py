#!/usr/bin/env python3
"""Offline checks, including genuine baseline archive validation. No live UI claims."""
import argparse, collections, json, sys, tempfile, unittest, zipfile
from pathlib import Path
from types import SimpleNamespace
from retry_c83_hf1 import *
from merge_c83_hf1 import load_retry,merge

class Test(unittest.TestCase):
    def test_radius_order(self):
        self.assertEqual(radius_inventory([('radius_end',True,'end'),('edge_index',False,'locked'),('radius_start',True,'start')]),['start','end'])
    def test_radius_fail_closed(self):
        good=[('radius_end',True,2),('edge_index',False,0),('radius_start',True,1)]
        for bad in [good[:-1],good+[good[0]],[('edge_index',True,0),good[0],good[2]],[good[0],good[1],('radius_start',False,1)],good+[('unknown',True,3)]]:
            with self.assertRaises(ValueError):radius_inventory(bad)
    def test_name_column(self):
        row=SimpleNamespace(left=8,right=318,top=410,height=lambda:20)
        header=SimpleNamespace(left=6,right=258)
        x,y=first_column_point(row,header);self.assertTrue(8<x<258);self.assertEqual(y,420)
        with self.assertRaises(ValueError):first_column_point(row,SimpleNamespace(left=310,right=318))
    def test_pinned_source(self):
        self.assertEqual(sha(SOURCE/'SHA256SUMS.txt'),MANIFEST)
        self.assertEqual(sha(SOURCE/'tools/s65_delta_ui/run_mega_c83.py'),ORIGINAL_RUNNER)
        self.assertEqual(len(C.CASES),53)
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);(p/'SHA256SUMS.txt').write_text('tampered')
            with self.assertRaises(ValueError):import_source(p)
    def test_original_baseline(self):
        self.assertEqual(sha(ORIGINAL),BASELINE)
        self.assertEqual(len(ROWS),53)
        self.assertEqual([r['id'] for r in ROWS if r['status']!='PASS'],list(TARGETS))
        self.assertEqual(collections.Counter(r['status'] for r in ROWS),{'PASS':50,'BLOCKED':2,'FAIL':1})
        self.assertEqual(GATE['sourceManifestSha256'],MANIFEST);self.assertEqual(GATE['executableSha256'],EXE)
    def test_merge_and_rejection(self):
        # Synthetic retry is held only in a disposable directory. It is never acceptance evidence.
        with tempfile.TemporaryDirectory() as tmp:
            def make(name,statuses=('PASS','PASS','PASS'),changes=None,gate_changes=None,missing=False):
                p=Path(tmp)/name;rows=[{'id':i,'status':s,'detail':'synthetic test only'} for i,s in zip(TARGETS,statuses)]
                report={'schema':'cad-delta65-candidate-v1','runnerSha256':sha(Path(__file__).with_name('retry_c83_hf1.py')),'sourceManifestSha256':MANIFEST,'executableSha256':EXE,'planned_inventory':list(C.CASES),'selected':list(TARGETS),'results':rows,'counts':dict(collections.Counter(statuses))};report.update(changes or {})
                with zipfile.ZipFile(p,'w') as z:
                    z.writestr('test/report.json',json.dumps(report));z.writestr('test/native_gate.json',json.dumps(dict(GATE,**(gate_changes or {}))))
                    for row in rows:
                        if row['status']=='PASS' and not missing:z.writestr('test/'+row['id']+'/final.png',b'\x89PNG\r\n\x1a\nsynthetic test only')
                return p
            p=make('pass.zip');result=merge(ORIGINAL,p,SOURCE);self.assertTrue(result['complete_pass']);self.assertEqual(result['counts'],{'PASS':53});self.assertFalse(result['formal_approval'])
            p=make('partial.zip',('PASS','BLOCKED','FAIL'));result=merge(ORIGINAL,p,SOURCE);self.assertFalse(result['complete_pass']);self.assertEqual(result['counts'],{'PASS':51,'BLOCKED':1,'FAIL':1})
            for p in [make('runner.zip',changes={'runnerSha256':'invalid'}),make('gate.zip',gate_changes={'executableSha256':'other'}),make('missing.zip',missing=True),make('coverage.zip',changes={'selected':list(TARGETS[:-1])}),make('counts.zip',changes={'counts':{'PASS':50}})]:
                with self.assertRaises(ValueError):load_retry(p,GATE,list(C.CASES))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);p.add_argument('--baseline',type=Path,required=True);a=p.parse_args();SOURCE=a.source.resolve();ORIGINAL=a.baseline;C=import_source(SOURCE)
    import merge_c83
    ROWS,GATE=merge_c83.load(ORIGINAL,SOURCE)
    unittest.main(argv=[sys.argv[0]])
