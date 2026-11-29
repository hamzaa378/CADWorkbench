"""Source contracts, not native CAD or GUI test results."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding='utf-8')
class EngineeringWorkflows39(unittest.TestCase):
    def test_registration(self):
        cmake=read('CMakeLists.txt');runner=read('tools/run_portable_regressions.py')
        for f in ('EngineeringEquationScene39.cpp','RobotPoseScene39.cpp','LinearStockPlan39.h'):
            self.assertIn(f,cmake)
        for f in ('engineering_equations_39_portable_tests.cpp','robot_pose_ik_39_portable_tests.cpp','linear_stock_plan_39_portable_tests.cpp'):
            self.assertIn(f,runner)
    def test_equation_native_guards(self):
        src=read('src/core/EngineeringEquationScene39.cpp')
        for t in ('parametricDefinitionCurrent','part->parameterLinks.contains','part->namedParameterFormulas.contains','equation39::plan','previewNamedParameterBatch','worksheetFingerprint39(*this,rows)','return setNamedParameterBatch'):
            self.assertIn(t,src)
        self.assertNotIn('checkpoint();',src)
    def test_worksheet_ui(self):
        ui=read('src/ui/MainWindow.cpp')
        f=ui.split('void MainWindow::showEngineeringEquations39(){',1)[1].split('void MainWindow::editNamedParameterBatch(){',1)[0]
        for t in ('previewEngineeringEquations39','applyEngineeringEquations39(reviewed,fingerprint','cad-engineering-equations-39-v1','found->bodyId','found->parameter','setDirectWriteFallback(false)','itemChanged','apply->setEnabled(false)'):
            self.assertIn(t,f)
    def test_pose_native(self):
        src=read('src/core/RobotPoseScene39.cpp')
        for t in ('industrialRobotRecipe38','robot39::targetOrientation','robot39::solve','reviewAssemblyPoseChecked36(selected,target,commit','&issue,sampleCount)','sampleCount<9||sampleCount>33'):
            self.assertIn(t,src)
        self.assertNotIn('checkpoint();',src)
        self.assertIn('int sampleCount=9',read('src/core/SceneDocument.h'))
        self.assertIn('planIndustrialRobotPose39(ids.last()',read('tests/articulated_assembly_scene_v170_tests.cpp'))
    def test_cut_ui(self):
        ui=read('src/ui/MainWindow.cpp')
        f=ui.split('void MainWindow::showLinearStockPlan39(){',1)[1].split('void MainWindow::showWorkshopPlanning()',1)[0]
        for t in ('cad::cut39::plan','setDirectWriteFallback(false)','save->setEnabled(false)','stock_code,bar,part','not automatically extracted from geometry'):
            self.assertIn(t,f)
    def test_native_equation_acceptance(self):
        self.assertIn('testEngineeringEquationWorksheet39();',read('tests/cadcore_tests.cpp'))
if __name__=='__main__':unittest.main()
