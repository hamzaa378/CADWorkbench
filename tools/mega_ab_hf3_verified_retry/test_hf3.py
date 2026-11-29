import unittest, json, subprocess, sys, tempfile, zipfile
from pathlib import Path
import retry_hf3 as h
import merge_hf3 as m
class Tests(unittest.TestCase):
    def test_exact_surface(self):
        self.assertEqual(h.surface_label({'name':'QA boundary face','body_type':'surface','occurrence_id':''}),'QA boundary face — Surface')
        self.assertEqual(h.surface_label({'name':'Part','component_name':'Gear','occurrence_id':'abcdefgh123'}),'Gear — occurrence abcdefgh')
        self.assertEqual(h.surface_label({'name':'Box'}),'Box')
    def test_click_plans(self):
        self.assertEqual(h.edge_points((168,26,814,457),0,.5),[(491,26),(814,242),(491,457),(168,242)])
        for inset,f in h.PROFILES:
            pts=h.edge_points((168,26,814,457),inset,f)
            self.assertEqual(len(set(pts)),4)
            self.assertTrue(all(0<x<982 and 0<y<483 for x,y in pts))
        self.assertEqual(len({tuple(h.edge_points((168,26,814,457),i,f)) for i,f in h.PROFILES}),7)
    def test_bad_click_plan(self):
        for v in [(4,.5),(0,.1)]:
            with self.assertRaises(ValueError):h.edge_points((168,26,814,457),*v)
        with self.assertRaises(ValueError):h.edge_points((0,0,10,10),0,.5)
    def test_rejection(self):
        self.assertEqual(h.classify_boundary('Selected edges must form one unambiguous closed loop; check gaps'),'retry_selection')
        self.assertEqual(h.classify_boundary('Select 3–16 edges forming one closed boundary.'),'retry_selection')
        self.assertEqual(h.classify_boundary('Create a detached positional-continuity surface patch?'),'review')
        self.assertEqual(h.classify_boundary('A selected edge is stale.'),'reject')
        self.assertIsNone(h.classify_boundary('Boundary patch'))
    def test_source_pins_fail_closed(self):
        with self.assertRaises(ValueError):h.validate_pins({},Path('.'),Path('notthere'))
    def test_report_reader_rejects_missing_screenshot(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'synthetic.zip';ident={'sourceManifestSha256':h.MANIFEST,'executableSha256':h.EXE};g={**ident,'ctestCount':130,'nativeConfigure':'PASS','nativeBuild':'PASS','nativeCTest':'PASS'};r={**ident,'schema':'cad-delta65-candidate-v1','runnerSha256':h.ORIGINAL_RUNNER,'selected':['x'],'results':[{'id':'x','status':'PASS'}],'counts':{'PASS':1}}
            with zipfile.ZipFile(p,'w') as z:z.writestr('x/report.json',json.dumps(r));z.writestr('x/native_gate.json',json.dumps(g))
            with self.assertRaisesRegex(ValueError,'screenshot'):m.load(p,h.ORIGINAL_RUNNER)
    def test_baseline_rejects_wrong_archive(self):
        with tempfile.TemporaryDirectory() as t:
            p=Path(t)/'x';p.write_bytes(b'not the original evidence')
            with self.assertRaisesRegex(ValueError,'differs'):m.merge(p,p)
if __name__=='__main__':unittest.main()
