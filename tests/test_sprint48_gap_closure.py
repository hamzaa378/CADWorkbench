"""Static wiring contracts; not execution of Qt or OCCT."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
class GapClosure(unittest.TestCase):
    def test_component(self):
        s=CORE.split('bool SceneDocument::reviewComponentSynchronization48(',1)[1].split('bool SceneDocument::reviewDrawingRefresh48(',1)[0]
        for x in ('staged.parts_=parts_', 'staged.synchronizeComponentOccurrences','linkedBodyImpact','if(audit.overlaps)return fail','if(commit){checkpoint();','p.hasInterleavedHistory','drawingSheetSourceStatus'):self.assertIn(x,s)
    def test_drawing(self):
        s=CORE.split('bool SceneDocument::reviewDrawingRefresh48(',1)[1].split('bool SceneDocument::compileSceneMotion47(',1)[0]
        for x in ('owners.size()>12','seen.contains(id)','!status.staleAnnotationIds.isEmpty()','staged.buildSavedDrawingSvgBatch','if(commit&&changed){checkpoint();'):self.assertIn(x,s)
    def test_recipe(self):
        s=UI.split('void MainWindow::showSceneMotion47(){',1)[1].split('void MainWindow::showSceneMotionTime47(){',1)[0]
        for x in ('cad-motion-recipe-48-v1','obj.value("inventory").toArray()!=inventory()', 'seen.contains(i)','file.size()>512*1024','Full scene review required','saveRecipe->setEnabled(false)','QSaveFile file(path)','compileSceneMotion47(times,ratios,false'):self.assertIn(x,s)
    def test_ui(self):
        for x in ('Review reusable component update','Review drawing source batch','Nominal drilling path planner','cad::drill48::plan','UNISSUED_NOMINAL','part.componentDefinitionId','part.hasDrawingSettings,!part.jointMotionKeyframes.isEmpty()'):self.assertIn(x,UI)
    def test_native_case(self):
        s=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
        for x in ('gapClosure48();','S48 preview detached','S48 duplicate batch rollback','S48 overlap rollback','S48 reopen reviewed links'):self.assertIn(x,s)
if __name__=='__main__':unittest.main()
