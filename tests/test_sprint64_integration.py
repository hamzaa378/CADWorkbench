import csv, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Sprint64(unittest.TestCase):
    def test_project_motion_persistence(self):
        c=(ROOT/'src/core/SceneDocument.cpp').read_text();h=(ROOT/'src/core/MotionProject64.h').read_text();m=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text()
        for v in ('motionLinks64_=previous.motionLinks64','motionLinks64_=next.motionLinks64','root.insert("motion_links_64"','motion64::decode(raw.toObject()','motionLinks64_=std::move(loadedMotion64)'):self.assertIn(v,c)
        self.assertIn('reuse52::rootRanges',h);self.assertIn('motion64::inventory(parts_)',m);self.assertIn('checkpoint();motionLinks64_=proposed',m)
    def test_patch_validation(self):
        c=(ROOT/'src/core/SurfaceModeling.cpp').read_text().split('bool makeBoundaryPatch64(',1)[1].split('bool makeRuledSurface(',1)[0]
        for v in ('boundary64::orient','BRepOffsetAPI_MakeFilling','GeomAbs_C0','fill.G0Error()>tolerance','validSurface(fill.Shape())','*result=TopoDS::Face'):self.assertIn(v,c)
    def test_rigid_pattern(self):
        c=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text().split('bool SceneDocument::reviewRigidPattern64(',1)[1].split('bool SceneDocument::reviewExplicitPattern60(',1)[0]
        for v in ('pattern64::valid','staged.duplicate','translation.Multiplied(rotation)','copy.shape=transformed','audit36','audit.overlaps','if(commit){checkpoint()'):self.assertIn(v,c)
    def test_migration_register(self):
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f: rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14);self.assertTrue(all(r['legacy_policy']=='KEEP' and r['s64_remaining_gate'] for r in rows))
