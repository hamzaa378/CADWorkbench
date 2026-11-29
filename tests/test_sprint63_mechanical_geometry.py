import csv, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Sprint63(unittest.TestCase):
    def test_batch_guards(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();body=core.split('bool SceneDocument::buildFastenerBatch63(',1)[1].split('bool SceneDocument::commitFastenerBatch63(',1)[0]
        for token in ('canReplaceProfileTarget55','BRepClass_FaceClassifier','BRepExtrema_DistShapeShape','mechanical63::spacing','volumes[i]','solids!=1','*output=working'):
            self.assertIn(token,body)
        self.assertLess(body.index('mechanical63::spacing'),body.index('buildHolePreview'))
    def test_flange_guards(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();body=core.split('bool SceneDocument::buildEdgeFlange63(',1)[1].split('bool SceneDocument::prepareCounterbore(',1)[0]
        for token in ('planarFaceOutline60','GC_MakeArcOfCircle','linkedBooleanResult(base,flange,"Fuse"','section.area*axis.Magnitude()','revision!=documentRevisionSerial()','checkpoint();parts_.append'):
            self.assertIn(token,body)
    def test_ui_native_contract(self):
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text();native=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('S63FastenerBatchAction','S63EdgeFlangeAction','Nominal convex pocket','mechanical63::pocket','commitFastenerBatch63','commitEdgeFlange63'):
            self.assertIn(token,ui)
        for token in ('mechanicalGeometry63();','S63 mixed blind fastener volumes','S63 trimmed face accepts clear fastener','S63 exact flange volume','S63 detached flange atomic undo'):
            self.assertIn(token,native)
    def test_migration(self):
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f: rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14);self.assertTrue(all(r['legacy_policy']=='KEEP' and r['s63_remaining_gate'] for r in rows))
        self.assertIn('trimmed',next(r['s63_remaining_gate'] for r in rows if r['id']=='U06'))
