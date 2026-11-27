"""Static source contracts, not native acceptance evidence."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8')
class Bridge40(unittest.TestCase):
    def test_registration(self):
        self.assertIn('src/core/BridgeGantry40.h',read('CMakeLists.txt'))
        self.assertIn('bridge_gantry_40_portable_tests.cpp',read('tools/run_portable_regressions.py'))
    def test_creation_staged(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::createBridgeGantry40(',1)[1].split('bool SceneDocument::bridgeStockDemand40(',1)[0]
        for token in ('BRepAlgoAPI_Cut','validShape','SceneDocument staged','addPrismaticJoint','setJointMotionKeyframesBatch','audit36','receipt40','checkpoint();parts_=std::move(staged.parts_)'):self.assertIn(token,f)
    def test_revision_identity(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::reviseBridgeGantry40(',1)[1].split('bool SceneDocument::createBridgeGantry40(',1)[0]
        for token in ('bridgeGantryRecipe40','p.id=oldPart.id','p.occurrenceId=oldPart.occurrenceId','p.componentDefinitionId=oldPart.componentDefinitionId','p.drawingSettings=oldPart.drawingSettings','if(commit){checkpoint()'):self.assertIn(token,f)
    def test_measured_stock(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::bridgeStockDemand40(',1)[1].split('\nnamespace {',1)[0]
        for token in ('bridgeGantryRecipe40','BRepBndLib::AddOptimal','spans[profile.axis]','volume36','Mixed assigned materials','lines.size()!=9'):self.assertIn(token,f)
        self.assertNotIn('checkpoint()',f)
    def test_persistence(self):
        f=read('src/core/SceneDocument.cpp');self.assertIn('item.insert("bridge_gantry_recipe_40",part.bridgeGantryRecipe40)',f);self.assertIn('loaded.bridgeGantryRecipe40=raw.toObject()',f)
    def test_ui_contract(self):
        f=read('src/ui/MainWindow.cpp');self.assertIn('S40BridgeCreateAction',f);self.assertIn('S40BridgeReviseAction',f);self.assertIn('document_.bridgeStockDemand40',f);self.assertIn('cad::bridge40::beam',f);self.assertIn('document_.reviseBridgeGantry40(anchor,dims(),revision->text(),false',f)
    def test_native_acceptance_registered(self):self.assertIn('bridgeGantry40();',read('tests/articulated_assembly_scene_v170_tests.cpp'))
if __name__=='__main__':unittest.main()
