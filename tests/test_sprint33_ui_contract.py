"""Independent release labeling, testability, and read-only dialog checks."""
import unittest
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import verify_s33_ui_contract
class Sprint33UiContractTests(unittest.TestCase):
    def test_diagnostic_dialog_contract(self):verify_s33_ui_contract.run()
    def test_native_build_not_claimed(self):
        source=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
        self.assertIn('NOT_RECORDED_BY_THIS_DIALOG',source)
        self.assertIn('engineering_approval",false',source)
    def test_registrations_unchanged(self):
        import re
        cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
        names=re.findall(r'(?m)^\s*add_test\(NAME\s+(\w+)',cmake)
        self.assertEqual(len(names),130)
        self.assertEqual(len(set(names)),130)
    def test_no_automatic_recognition_as_test_pass(self):
        source=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
        method=source.split('void MainWindow::showUiTestingReadiness33(){',1)[1].split('bool MainWindow::saveFile(bool as)',1)[0]
        self.assertNotIn('PASSED_NATIVE_TESTS',method)
        self.assertNotIn('APPROVED_FOR_MANUFACTURING',method)
if __name__=='__main__':unittest.main()
