"""Source integration contracts only; native C++ tests exercise actual document operations."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
DOC=(ROOT/'src/core/SceneDocument.cpp').read_text(encoding='utf-8')
NATIVE=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
def method(name):return CORE.split('bool SceneDocument::'+name+'(',1)[1].split('\nbool SceneDocument::',1)[0]
class CartesianSource(unittest.TestCase):
    def test_registration(self):
        self.assertIn('src/core/CartesianMachine37.h',(ROOT/'CMakeLists.txt').read_text())
        self.assertIn('cartesian_machine_37_portable_tests.cpp',(ROOT/'tools/run_portable_regressions.py').read_text())
        self.assertIn('cartesianMachine37();',NATIVE)
    def test_atomic_creation(self):
        s=method('createCartesianMachine37');self.assertEqual(s.count('checkpoint();'),1)
        for token in ('BRepAlgoAPI_Cut cut','solids!=1','staged.insertComponentOccurrence','staged.addPrismaticJoint','staged.addRigidJoint','corner<8','audit36(sample.parts_','if(audit.overlaps)','receipt37(d,label'):
            self.assertLess(s.index(token),s.index('checkpoint();'))
    def test_revision_guard(self):
        s=method('cartesianMachineRecipe37')
        for t in ('parts_.size()!=33','receiptDigest36(receipt)','signature36(p)','p.hasShapeFeatureTree','linkedBodyImpact','uniqueDefinitions'):
            self.assertIn(t,s)
    def test_revision_atomic_and_remap(self):
        s=method('reviseCartesianMachine37');self.assertEqual(s.count('checkpoint();'),1)
        for t in ('staged.createCartesianMachine37','p.id=oldPart.id','p.occurrenceId=oldPart.occurrenceId','p.componentDefinitionId=oldPart.componentDefinitionId','p.drawingSettings=oldPart.drawingSettings','staged.cartesianMachineRecipe37'):
            self.assertLess(s.index(t),s.index('if(commit){checkpoint();'))
    def test_persistence(self):
        for t in ('item.insert("cartesian_machine_recipe_37",part.cartesianMachineRecipe37)','itemObject.value("cartesian_machine_recipe_37")','cad-cartesian-machine-37-v1'):
            self.assertIn(t,DOC)
    def test_ui_integration(self):
        for t in ('S37CartesianMachineAction','S37CartesianRevisionAction','S37MachinePreview','S37TargetReview','cartesian37::massBudget','cartesian37::coordinatesForTool','document_.createCartesianMachine37','document_.reviseCartesianMachine37'):
            self.assertIn(t,UI)
if __name__=='__main__':unittest.main()
