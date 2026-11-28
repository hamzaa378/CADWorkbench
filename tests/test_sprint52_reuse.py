"""Static wiring assertions, not native UI execution."""
import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1]
U=(R/'src/ui/EngineeringFoundations49.cpp').read_text()
M=(R/'src/ui/MainWindow.cpp').read_text()
class Reuse52(unittest.TestCase):
    def test_configuration(self):
        a=U.split('MainWindow::previewConfigurationSweep49(',1)[1].split('void MainWindow::showContour52',1)[0]
        for token in ('cad-configuration-52-v1','cad::reuse52::configuration','document_.previewEngineeringEquations39(proposed','openedRevision!=document_.documentRevisionSerial()','Save selected configuration...','Preview saved configuration...'):
            self.assertIn(token,a)
        self.assertNotIn('applyEngineeringEquations39',a)
    def test_motion_limits(self):
        a=U.split('connect(limits,',1)[1].split('connect(preview,',1)[0]
        self.assertIn('cad::reuse52::rootRanges',a)
        self.assertIn('not collision-free',a)
        self.assertNotIn('compileSceneMotion47',a)
    def test_contour(self):
        self.assertIn('S52ContourAction',M)
        self.assertIn('pocket50,contour52,exportBomAction',M)
        self.assertIn('cad::machining52::contour',U)
        self.assertIn('neutral49::audit', (R/'src/core/NeutralContour52.h').read_text())
    def test_drawing(self):
        a=M.split('void MainWindow::showDrawingRefresh48(){',1)[1].split('void MainWindow::showDrillPath48(){',1)[0]
        for token in ('Export diagnostics...', 'diagnosticRevision!=document_.documentRevisionSerial()', 'QSaveFile file(path)', 'target.isSymLink()', 'exportDiagnostics->setEnabled(false)'):
            self.assertIn(token,a)
