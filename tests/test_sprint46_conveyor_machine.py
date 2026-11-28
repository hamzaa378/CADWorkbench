"""Static integration assertions, not live Qt or OCCT acceptance."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
class ConveyorMachineContract(unittest.TestCase):
    def test_workspace_reuses_actions(self):
        self.assertIn('Create indexed belt conveyor...',UI)
        self.assertIn('{"Conveyors",{conveyor45,conveyor46}}',UI)
        self.assertIn('tabForWorkspace[]={1,3,6,4,5,7,8,9}',UI)
    def test_preview_export_and_commit_invalidate(self):
        body=UI.split('void MainWindow::showConveyorMachine46(){',1)[1].split('void MainWindow::showTransmission41()',1)[0]
        for token in ('createConveyorMachine46(d,false','createConveyorMachine46(reviewed,true','revision!=document_.documentRevisionSerial()','valid=false','create->setEnabled(false)','save->setEnabled(false)','QSaveFile','UNISSUED_NOMINAL','QDoubleSpinBox::valueChanged','QLineEdit::textChanged'):
            self.assertIn(token,body)
    def test_atomic_scene_and_sample_checks(self):
        body=CORE.split('bool SceneDocument::createConveyorMachine46(',1)[1].split('} // namespace cad',1)[0]
        for token in ('!parts_.isEmpty()','staged.createFrameMembers41','validShape(shape','std::abs(volume36(shape)-def.volume)','setJointMotionKeyframesBatch','sample.solveAssemblyPose','audit36(sample.parts_','audit.overlaps','frameStockDemand41(stockIds','if(commit){checkpoint();parts_=std::move(staged.parts_);}'):
            self.assertIn(token,body)
        self.assertEqual(body.count('if(commit){checkpoint();'),1)
        self.assertIn('ids[7],1,0,0,-5,plan.travelMax',body)
    def test_native_fixture_registered_not_claimed(self):
        test=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
        for token in ('indexedConveyor46();','conveyor pose and track persistence','frame stock unchanged after move and reopen'):
            self.assertIn(token,test)
if __name__=='__main__':unittest.main()
