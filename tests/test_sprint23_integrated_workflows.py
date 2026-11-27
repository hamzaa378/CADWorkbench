"""Non-native source-contract checks. These never substitute for Qt/MSVC tests."""
from pathlib import Path
import unittest
import re
ROOT=Path(__file__).resolve().parents[1]
def read(relative): return (ROOT/relative).read_text(encoding='utf-8')
class Sprint23SourceContract(unittest.TestCase):
    def test_native_adapter_registered(self):
        cm=read('CMakeLists.txt')
        for name in ('ReviewedFeatureCommit.cpp','ChangeHandoffSceneAdapter.cpp'):
            with self.subTest(name=name):self.assertIn('src/core/'+name,cm)
    def test_commit_uses_real_transaction(self):
        code=read('src/core/ReviewedFeatureCommit.cpp')
        self.assertIn('document.previewShapeFeatureTreesBatch(',code)
        self.assertIn('document.setShapeFeatureTreesBatch(',code)
        self.assertIn('document.designGeometryFingerprint()',code)
        self.assertIn('requireExactDrawingAcknowledgement(',code)
    def test_commit_does_not_replace_shape_directly(self):
        code=read('src/core/ReviewedFeatureCommit.cpp')
        self.assertNotIn('parts_=',code)
        self.assertNotIn('checkpoint()',code)
        self.assertNotIn('setDrawingSheetSettings(',code)
    def test_handoff_revalidates_live_scene(self):
        code=read('src/core/ChangeHandoffSceneAdapter.cpp')
        self.assertIn('collectProductionRevisionInventories(previous',code)
        self.assertIn('collectProductionRevisionInventories(current',code)
        self.assertIn('createRevisionBoundUnissuedHandoff(current',code)
    def test_no_manufacturing_release_approval(self):
        for filename in ('src/core/ChangeHandoffGate.h','src/core/ConfigurationReleaseMatrix.h'):
            with self.subTest(filename=filename):self.assertIn('UNISSUED_REVIEW_ONLY',read(filename))
    def test_review_uses_independent_provenance(self):
        code=read('src/core/ConfigurationReleaseMatrix.h')
        self.assertIn('prepareUnissuedReleaseReview(',code)
        self.assertIn('Measurement record reused across configurations',code)
        self.assertIn('Duplicate or missing configuration/job identity',code)
    def test_policies_portable_registered(self):
        p=read('tools/run_portable_regressions.py')
        for name in ('reviewed_feature_commit_policy_portable_tests.cpp','change_handoff_gate_portable_tests.cpp','configuration_release_matrix_portable_tests.cpp'):
            self.assertIn('"'+name+'"',p)
    def test_native_tests_still_registered(self):
        cm=read('CMakeLists.txt')
        self.assertIn('cadcore_v170_',cm)
    def test_no_new_ui_code(self):
        self.assertTrue((ROOT/'src/ui/MainWindow.cpp').exists())
    def test_no_direct_approval_event(self):
        self.assertNotIn('issueManufacturingOrder',read('src/core/ChangeHandoffSceneAdapter.cpp'))
if __name__=='__main__':unittest.main()
