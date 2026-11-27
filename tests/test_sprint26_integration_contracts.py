"""Sprint 26 source-only regression contracts. NOT native Qt/OCCT runtime tests."""
import ast
import pathlib
import re
import unittest
ROOT = pathlib.Path(__file__).resolve().parents[1]

class Sprint26SourceContracts(unittest.TestCase):
    def test_feature_session_uses_existing_atomic_batch_and_rechecks(self):
        source = (ROOT/'src/core/FeatureEditReviewSession.cpp').read_text()
        for phrase in ('previewShapeFeatureTreesBatch', 'commitReviewedFeatureTreesBatch',
                       'originalPreviewUtf8', 'designGeometryFingerprint()',
                       'proposalDigest(proposals)', 'mayCommit('):
            with self.subTest(phrase=phrase):self.assertIn(phrase,source)
        self.assertIn('setShapeFeatureTreesBatch(proposals',
                      (ROOT/'src/core/ReviewedFeatureCommit.cpp').read_text())

    def test_saved_assembly_review_requires_all_solids_and_geometry_revision(self):
        source=(ROOT/'src/core/CompleteAssemblyMotionReview.cpp').read_text()
        for phrase in ('doc.parts()', 'part.isSurfaceBody', 'geometryToken',
                       'generateAllPairs', 'reviewSavedArticulatedPathExact',
                       'designGeometryFingerprint()', 'all_saved_solids_included'):
            with self.subTest(phrase=phrase):self.assertIn(phrase,source)

    def test_recovery_restores_only_new_directory(self):
        source=(ROOT/'src/core/RecoveryRestore.cpp').read_text()
        for phrase in ('verifySavedSceneRecoveryCheckpoint', 'parent.mkdir',
                       'QSaveFile output', 'setDirectWriteFallback(false)',
                       'RecoveredDesign.cadscene', 'snapshot_of_unsaved_edits',
                       'RECOVERED_COPY_VERIFIED_NOT_ACTIVATED'):
            with self.subTest(phrase=phrase):self.assertIn(phrase,source)
        self.assertNotIn('document.saveAs',source)

    def test_native_and_portable_sources_registered(self):
        cmake=(ROOT/'CMakeLists.txt').read_text()
        portable=(ROOT/'tools/run_portable_regressions.py').read_text()
        for path in ('FeatureEditReviewSession.cpp','CompleteAssemblyMotionReview.cpp',
                     'RecoveryRestore.cpp'):
            self.assertIn('src/core/'+path,cmake)
        for name in ('feature_edit_session_policy_portable_tests.cpp',
                     'complete_assembly_motion_policy_portable_tests.cpp',
                     'recovery_restore_policy_portable_tests.cpp'):
            self.assertIn(name,portable)
        ast.parse(portable)
        count=len(re.findall(r'add_test\s*\(\s*NAME\s+[A-Za-z0-9_]+',cmake))
        self.assertEqual(count,130)

    def test_source_policy_requires_no_automation(self):
        forbidden=('pywinauto','uiautomation','ui_automation')
        for path in (ROOT/'src/core').glob('*Sprint26*'):
            self.assertFalse(any(k in path.name.lower() for k in forbidden))

if __name__=='__main__':unittest.main()
