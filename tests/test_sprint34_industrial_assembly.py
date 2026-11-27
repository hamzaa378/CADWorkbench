"""Integration/source checks; real Qt and OCCT assertions are in native CTest."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialAssembly34.cpp').read_text()
UI=(ROOT/'src/ui/MainWindow.cpp').read_text()
class IndustrialAssemblyTests(unittest.TestCase):
    def test_single_staged_creation(self):
        body=CORE.split('bool SceneDocument::createRobotArm34',1)[1].split('bool SceneDocument::assemblyPoseScope34',1)[0]
        self.assertIn('!parts_.isEmpty()',body)
        self.assertEqual(body.count('checkpoint();'),1)
        self.assertIn('staged.insertComponentOccurrence(ids[6]',body)
        self.assertLess(body.index('staged.setJointMotionKeyframesBatch'),body.index('checkpoint();'))
    def test_review_transaction(self):
        body=CORE.split('bool SceneDocument::reviewAssemblyPose34',1)[1]
        self.assertIn('staged.solveAssemblyPose',body)
        self.assertIn('if(commit&&changed){checkpoint();',body)
        self.assertIn('linkedBodyImpact',body)
        self.assertIn('hasShapeFeatureTree',body)
    def test_scoped_motion_no_extrapolation(self):
        body=CORE.split('bool SceneDocument::sampleAssemblyTracks34',1)[1].split('bool SceneDocument::reviewAssemblyPose34',1)[0]
        self.assertIn('assemblyPoseScope34',body)
        self.assertIn('auditKeyframeRates',body)
        self.assertIn('No extrapolation',body)
        self.assertNotIn('checkpoint()',body)
    def test_ui_routes(self):
        for value in ('S34RobotArmStarterAction','S34AssemblyPoseWorkspaceAction','S34JointTargetTable','S34PoseReviewDialog','S34RobotArmReviewDialog'):
            self.assertIn(value,UI)
        self.assertLess(UI.index('reviewAssemblyPose34(anchor,desired,false'),UI.index('reviewAssemblyPose34(anchor,desired,true'))
        self.assertIn('sampleAssemblyTracks34(anchor,time',UI)
    def test_native_route_and_hotfix(self):
        cmake=(ROOT/'CMakeLists.txt').read_text()
        self.assertIn('src/core/IndustrialAssembly34.cpp',cmake)
        self.assertIn('cadcore_v170_articulated_scene_transaction',cmake)
        self.assertIn('robotArm34();',(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text())
        self.assertIn('serialized.isEmpty()', (ROOT/'src/core/ReviewedSketchBatch.cpp').read_text())
if __name__=='__main__':unittest.main()
