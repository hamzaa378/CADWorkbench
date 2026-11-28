"""Source contracts for S55. Geometry reference and native tests are separate."""
import csv, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Sprint55(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.core=(ROOT/'src/core/SceneDocument.cpp').read_text()
        cls.ui=(ROOT/'src/ui/MainWindow.cpp').read_text()
        cls.native=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
    def test_in_place_guard(self):
        code=self.core.split('bool SceneDocument::canReplaceProfileTarget55',1)[1].split('bool SceneDocument::thickenSurfaceBody',1)[0]
        for token in ('hasParametricDefinition','hasShapeFeatureTree','hasInterleavedHistory','hasLinkedBoolean','componentDefinitionId','assemblyJointParentBodyId','liveRigidMates_','liveArticulatedJoints_','frameMemberRecipe41','propagateLinkedBodies(&staged,error)','checkpoint();parts_=std::move(staged)','reviewedRevision!=documentRevisionSerial()'):
            self.assertIn(token,code)
    def test_hollow_loft_checks(self):
        code=self.core.split('bool SceneDocument::buildFaceSolid53',1)[1].split('bool SceneDocument::buildProfileSolid54',1)[0]
        for token in ('innerCount>1','innerLoopOrder.isEmpty()','loftWires(innerWires,&bore)','linkedBooleanResult(candidate,bore,"Cut"','outerProps.Mass()-boreProps.Mass()','validShape(solid,error)'):
            self.assertIn(token,code)
    def test_closed_sweep_opt_in(self):
        code=self.core.split('bool SceneDocument::buildProfileSolid54',1)[1].split('bool SceneDocument::canReplaceProfileTarget55',1)[0]
        for token in ('request.allowClosedPath','pathIndex==request.path.size()-1','endTangent.Dot(firstTangent)','Duplicate path edge','Path has a sharp corner','propagateLinkedBodies(&staged,error)'):
            self.assertIn(token,code)
    def test_configuration_copy(self):
        code=self.ui.split('void MainWindow::extractConfiguredModel55',1)[1].split('void MainWindow::extrudeSelectedFace53',1)[0]
        for token in ('readPackage(path,&pkg','QTemporaryDir stage','detached.applyDesignConfiguration','detached.saveAs','reopened.load','activeDesignConfiguration!=choice.name','package53::writeNew(target,bytes','Qt::PlainText'):
            self.assertIn(token,code)
        self.assertNotIn('document_.',code)
        self.assertIn('extractConfiguredModel55(chosen)',self.ui)
    def test_native_registration_and_migration(self):
        for token in ('profileClosure55();','S55 dependent failure rolls back','S55 successful dependent rebuild','S55 hollow frustum volume','S55 closed ring sweep','S55 detached variant preserves source'):
            self.assertIn(token,self.native)
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f: rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14);self.assertTrue(all(row['legacy_policy']=='KEEP' for row in rows))
        self.assertTrue(all(row['s55_state']=='EXTENDED_SOURCE' for row in rows if row['id'] in ('U01','U02','U03','U04','U13')))
if __name__=='__main__':unittest.main()
