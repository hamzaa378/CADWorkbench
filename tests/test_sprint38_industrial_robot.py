"""Source contracts (not substitute for native document/GUI tests)."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
DOC=(ROOT/'src/core/SceneDocument.cpp').read_text(encoding='utf-8')
NATIVE=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
def method(name):return CORE.split('bool SceneDocument::'+name+'(',1)[1].split('\nbool SceneDocument::',1)[0]
class RobotSource(unittest.TestCase):
    def test_registration(self):
        self.assertIn('src/core/IndustrialRobot38.h',(ROOT/'CMakeLists.txt').read_text())
        self.assertIn('industrial_robot_38_portable_tests.cpp',(ROOT/'tools/run_portable_regressions.py').read_text())
        self.assertIn('industrialRobot38();',NATIVE)
    def test_atomic_creation(self):
        s=method('createIndustrialRobot38');self.assertEqual(s.count('checkpoint();'),1)
        for t in ('BRepAlgoAPI_Cut cut','solids!=1','staged.insertComponentOccurrence','staged.addRevoluteJoint','staged.addRigidJoint','sample.reviewAssemblyPose34','audit36(sample.parts_','if(audit.overlaps)','receipt38(d,label'):
            self.assertLess(s.index(t),s.index('checkpoint();'))
    def test_revision_guard(self):
        s=method('industrialRobotRecipe38')
        for t in ('parts_.size()!=25','receiptDigest36(receipt)','signature36(p)','p.hasShapeFeatureTree','linkedBodyImpact','uniqueDefinitions'):
            self.assertIn(t,s)
    def test_revision_identity(self):
        s=method('reviseIndustrialRobot38');self.assertEqual(s.count('checkpoint();'),1)
        for t in ('staged.createIndustrialRobot38','p.id=oldPart.id','p.occurrenceId=oldPart.occurrenceId','p.componentDefinitionId=oldPart.componentDefinitionId','p.drawingSettings=oldPart.drawingSettings','staged.industrialRobotRecipe38'):
            self.assertLess(s.index(t),s.index('if(commit){checkpoint();'))
    def test_plan_checked(self):
        s=method('planIndustrialRobotTarget38')
        for t in ('industrialRobotRecipe38(selected','robot38::solvePosition','reviewAssemblyPoseChecked36(selected,target,commit','&issue,9)'):
            self.assertIn(t,s)
        self.assertNotIn('checkpoint();',s)
    def test_worksheet(self):
        s=method('industrialRobotWorksheet38')
        for t in ('industrialRobotRecipe38(selected','robot38::gravity','source_receipt_sha256','proposed_centroid_mm','downstream_mass_with_payload_kg','NOMINAL_ANALYSIS_ONLY'):
            self.assertIn(t,s)
        self.assertNotIn('checkpoint();',s)
        for t in ('S38RobotWorksheetAction','S38WorksheetPreview','document_.industrialRobotWorksheet38','setDirectWriteFallback(false)'):
            self.assertIn(t,UI)
    def test_persistence(self):
        for t in ('item.insert("industrial_robot_recipe_38",part.industrialRobotRecipe38)','itemObject.value("industrial_robot_recipe_38")','cad-industrial-robot-38-v1'):
            self.assertIn(t,DOC)
    def test_ui(self):
        for t in ('S38RobotCreateAction','S38RobotReviseAction','S38RobotTargetAction','S38RobotPreview','S38ToolTargetDialog','robot38::gravity','document_.createIndustrialRobot38','document_.reviseIndustrialRobot38','document_.planIndustrialRobotTarget38','Robot target blocked'):
            self.assertIn(t,UI)
if __name__=='__main__':unittest.main()
