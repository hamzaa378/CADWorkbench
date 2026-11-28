import sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'tools'))
import model_package53 as packages
class Sprint54(unittest.TestCase):
    def test_version_states(self):
        a=dict(name='Gripper',author='Workshop',version='1',license='Reuse')
        for changes,payload,expected in [({},b'a','SAME_REVISION_BYTES'),({},b'b','VERSION_CONFLICT'),({'license':'Other'},b'a','TERMS_CONFLICT'),({'version':'2'},b'a','DIFFERENT_LABEL_SAME_BYTES'),({'version':'2'},b'b','DIFFERENT_LABEL_DIFFERENT_BYTES'),({'author':'Other'},b'a','DIFFERENT_DECLARED_FAMILY')]:
            with self.subTest(expected=expected):self.assertEqual(packages.compare_revisions((a,b'a'),(dict(a,**changes),payload)),expected)
    def test_common_modes_and_native_guard(self):
        code=(ROOT/'src/core/SceneDocument.cpp').read_text().split('bool SceneDocument::buildProfileSolid54',1)[1].split('bool SceneDocument::thickenSurfaceBody',1)[0]
        for token in ('BRepPrimAPI_MakeRevol','BRepOffsetAPI_MakePipe','target->geometryToken!=request.targetToken','linkedSketchFuseEffective','linkedSketchCutEffective','singleSolid(result)','reviewedRevision!=documentRevisionSerial()','checkpoint();parts_.append','BRepBuilderAPI_Copy targetCopy','Duplicate path edge','Path has a sharp corner','profile crosses the rotation axis'):
            self.assertIn(token,code)
    def test_ui_wiring(self):
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text()
        for token in ('S54RevolveAction','S54CaptureSweepAction','S54SweepAction','S54ProfileResultDialog','S54ImportLibraryAction','S54CompareLibraryAction','sweepRevision54_!=document_.documentRevisionSerial()','document_.commitProfileSolid54','Join as separate copy','S54SweepPathDialog','S54ReversePath','compareRevisions54'):
            self.assertIn(token,ui)
    def test_migration_keeps_legacy(self):
        import csv
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f: rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14);self.assertTrue(all(row['legacy_policy']=='KEEP' for row in rows))
        self.assertTrue(all(row['s54_state']=='IMPLEMENTED_SOURCE' for row in rows if row['id'] in ('U01','U02','U03','U04','U13')))
    def test_native_case_registered_in_existing_suite(self):
        text=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        self.assertIn('void profileSolids54()',text);self.assertIn('profileSolids54();',text)
if __name__=='__main__':unittest.main()
