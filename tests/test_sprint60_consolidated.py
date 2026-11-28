import sys, unittest, tempfile, json, hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import model_catalog60 as catalog

def package(path,scene=b'fixture bytes',version='1',license='Reuse'):
    h={'schema':1,'name':'Bracket','author':'Lab','version':version,'license':license,'bytes':len(scene),'sha256':hashlib.sha256(scene).hexdigest()}
    path.write_bytes(b'CADWORKBENCH-MODEL-1\n'+json.dumps(h).encode()+b'\n'+scene)
class Sprint60(unittest.TestCase):
    def test_catalogue_revisions(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);package(root/'a.cadmodel');package(root/'b.cadmodel');a=catalog.scan(root);self.assertEqual(len(a['rows']),2);self.assertFalse(a['conflicts']);self.assertEqual(a['rows'][0]['revision'],a['rows'][1]['revision'])
            package(root/'b.cadmodel',b'different');b=catalog.scan(root);self.assertEqual(len(b['conflicts']),1);self.assertEqual(catalog.compare(a,b)['changed'],['b.cadmodel']);self.assertFalse(b['authenticated'])
            package(root/'b.cadmodel',b'different',version='2');self.assertFalse(catalog.scan(root)['conflicts'])
            (root/'a.cadmodel').unlink();(root/'invalid.cadmodel').write_bytes(b'bad');c=catalog.scan(root);self.assertEqual(len(c['rejected']),1);self.assertEqual(catalog.compare(b,c)['removed'],['a.cadmodel'])
            p=root/'index.json';catalog.write_new(p,c);self.assertEqual(json.loads(p.read_text()),c)
            with self.assertRaises(FileExistsError):catalog.write_new(p,c)
    def test_catalogue_terms_conflict(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d);package(p/'a.cadmodel');package(p/'b.cadmodel',license='No reuse');self.assertEqual(len(catalog.scan(p)['conflicts']),1)
    def test_native_source_contracts(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();ui=(ROOT/'src/ui/MainWindow.cpp').read_text();recipe=(ROOT/'src/core/ProfileRecipe60.h').read_text()
        for token in ('innerLoopOrder','innerGroups','complete permutation','buildFaceHoleBatch60','planar60::holes','commitMachiningShape(face.partId,face.geometryToken,result,error)','buildMultiLoopSketch60','buildSketchExtrusion(loops[i]','planarFaceOutline60','commitMultiLoopSketch60'):
            self.assertIn(token,core)
        for token in ('saveProfileRecipe60','loadProfileRecipe60','previewProfileRequest60','Explicit inner-loop correspondence','S60FaceHoleBatchAction','S60MultiLoopAction','S60PlanarWorkshopAction','document_.planarFaceOutline60','document_.commitFaceHoleBatch60','document_.commitMultiLoopSketch60','cad::planar60::contour','cad::planar60::bend','S60ExplicitPatternAction','document_.reviewExplicitPattern60','Select affected sheets'):
            self.assertIn(token,ui)
        for token in ('cad-profile-recipe-60-v1','Duplicate section reference','Duplicate path reference','Invalid inner-loop permutation','targetToken','std::isfinite'):
            self.assertIn(token,recipe)
    def test_legacy_migration_retained(self):
        import csv
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f:rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14);self.assertTrue(all(r['legacy_policy']=='KEEP' for r in rows))
if __name__=='__main__':unittest.main()
