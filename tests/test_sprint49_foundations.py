"""Source-level wiring only: no claim of a native Qt/OCCT execution."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
NEW=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text(encoding='utf-8')
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
class Foundations(unittest.TestCase):
    def test_motion(self):
        for token in ('r.absolute,r.leaderAnchor,r.followerAnchor','compileSceneMotion47','absolute anchors leader'):
            self.assertIn(token,CORE)
        for token in ('cad-absolute-links-49-v1','obj.value("inventory").toArray()!=inventory()','compileSceneMotion47({},reviewed,false','compileSceneMotion47({},reviewed,true','revision!=document_.documentRevisionSerial()'):
            self.assertIn(token,NEW)
    def test_combined_drawing(self):
        scope=CORE.split('bool SceneDocument::reviewDrawingRepair49(',1)[1].split('bool SceneDocument::compileSceneMotion47(',1)[0]
        for token in ('staged.parts_=parts_','Stale GD&T requires independent review','staged.reviewDrawingEdgeReviewBatch','staged.reviewDrawingRefresh48','if(commit&&changed){checkpoint();'):
            self.assertIn(token,scope)
        self.assertIn('reviewedRepair?document_.reviewDrawingRepair49',UI)
    def test_configuration(self):
        self.assertIn('previewConfigurationSweep49(readRows(),&dialog)',UI)
        self.assertIn('cad::sweep49::prepare',NEW)
        self.assertIn('document_.previewEngineeringEquations39(proposed',NEW)
        sweep=NEW.split('MainWindow::previewConfigurationSweep49(',1)[1]
        self.assertNotIn('applyEngineeringEquations39',sweep)
    def test_machining(self):
        self.assertIn('cad::machining49::face',NEW)
        self.assertIn('UNISSUED_NOMINAL',NEW)
        self.assertIn('neutral49::audit', (ROOT/'src/core/DrillPath48.h').read_text())
        self.assertIn('src/ui/EngineeringFoundations49.cpp',(ROOT/'CMakeLists.txt').read_text())
    def test_native_subcase(self):
        s=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('foundations49();','S49 stale GD&T blocks whole repair batch','S49 combined repair undo redo','S49 absolute anchors independent of current pose'):
            self.assertIn(token,s)
if __name__=='__main__':unittest.main()
