"""Static integration guards; the Qt dialog itself requires a native build."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
class ConveyorContract(unittest.TestCase):
    def test_new_workspace_preserves_existing_tab_mapping(self):
        names=['File','Create','Modify','Assembly','Inspect','View','Drawing','Sheet Metal','Surface','Industrial']
        indices=[UI.index('addRibbonTab("'+n+'"') for n in names]
        self.assertEqual(indices,sorted(indices))
        self.assertIn('tabForWorkspace[]={1,3,6,4,5,7,8,9}',UI)
        self.assertIn('tabIndex==9?7:',UI)
    def test_reuses_existing_actions(self):
        chunk=UI.split('addRibbonTab("Industrial"',1)[1].split('auto* quickAccess=',1)[0]
        for token in ['robot38','cartesian37','bridge40','stage36','shaftModule35','conveyor45','poseWorkspace34','robotPose39','stock39','transmission41','documentAuditAction']:
            self.assertIn(token,chunk)
    def test_review_is_required_and_invalidated(self):
        body=UI.split('void MainWindow::showConveyor45(){',1)[1].split('void MainWindow::showTransmission41()',1)[0]
        for token in ['createFrameMembers41(rows,false','createFrameMembers41(reviewedRows,true','reviewedRevision!=document_.documentRevisionSerial()','reviewedRows.clear()','create->setEnabled(false)','save->setEnabled(false)','QDoubleSpinBox::valueChanged','QLineEdit::textChanged','QSaveFile','UNISSUED']:
            self.assertIn(token,body)
        self.assertIn('void showConveyor45();',(ROOT/'src/ui/MainWindow.h').read_text())
if __name__=='__main__': unittest.main()
