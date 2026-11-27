"""Source-only integration contracts. Not proof of Qt/OCCT native compilation."""
from pathlib import Path
import re,unittest
ROOT=Path(__file__).resolve().parents[1]
CPP=(ROOT/'src/core/SceneDocument.cpp').read_text()
H=(ROOT/'src/core/SceneDocument.h').read_text()
REVIEW=(ROOT/'src/core/ReviewedSketchBatch.cpp').read_text()
CMAKE=(ROOT/'CMakeLists.txt').read_text()
PORTABLE=(ROOT/'tools/run_portable_regressions.py').read_text()
NATIVE=(ROOT/'tests/linked_sketch_extrusion_v170_tests.cpp').read_text()
class Sprint27SketchIntegrationContracts(unittest.TestCase):
    def test_staged_multi_sketch_rebuild_then_one_commit(self):
        self.assertIn('stageConstrainedSketchBatch(',CPP)
        section=CPP.split('bool SceneDocument::stageConstrainedSketchBatch(',1)[1].split('bool SceneDocument::previewConstrainedSketchBatch(',1)[0]
        for phrase in ('buildSketchExtrusion(', 'rebuildShapeFeatureTree(',
                       'sketch_topology::validate(', 'propagateLinkedBodies(&pending',
                       'shapeFeatureCachedOutputs=', 'constrainedPolygonSketch=',
                       'constrainedPolygonGeometryToken=', 'geometryToken=generatedId()'):
            with self.subTest(phrase=phrase):self.assertIn(phrase,section)
        self.assertLess(section.index('for(auto it=edits.cbegin()'),section.index('propagateLinkedBodies(&pending'))
        commit=CPP.split('bool SceneDocument::setConstrainedSketchBatch(',1)[1].split('bool SceneDocument::addParametricRectangularExtrusionAt(',1)[0]
        self.assertLess(commit.index('stageConstrainedSketchBatch('),commit.index('checkpoint();'))
        self.assertEqual(commit.count('checkpoint();'),1)
        self.assertIn('parts_=std::move(pending)',commit)

    def test_preview_is_detached_and_invalidation_is_read_only(self):
        preview=CPP.split('bool SceneDocument::previewConstrainedSketchBatch(',1)[1].split('bool SceneDocument::setConstrainedSketchBatch(',1)[0]
        for phrase in ('SceneDocument detached;', 'drawingSheetSourceStatus(',
                       'newly_stale_sheets', 'newly_stale_annotations',
                       'assembly_members_requiring_review','occt_face_edge_names_preserved',
                       'READ_ONLY'):
            with self.subTest(phrase=phrase):self.assertIn(phrase,preview)
        self.assertNotIn('checkpoint()',preview)
        self.assertNotIn('checkpoint()',preview)

    def test_session_defends_against_time_of_check_time_of_use(self):
        for phrase in ('documentRevisionSerial()', 'designGeometryFingerprint()',
                       'proposalBytes(edits)', 'previewConstrainedSketchBatch(',
                       'session.previewJson','preview!=session.previewJson',
                       'sketch_batch::mayCommit(', 'setConstrainedSketchBatch('):
            with self.subTest(phrase=phrase):self.assertIn(phrase,REVIEW)
        self.assertLess(REVIEW.index('sketch_batch::mayCommit('),REVIEW.index('setConstrainedSketchBatch('))
        self.assertIn('documentRevisionSerial() const noexcept',H)

    def test_no_silent_occt_edge_reattachment_claim(self):
        topology=(ROOT/'src/core/SketchTopologyRevisionPolicy.h').read_text()
        self.assertIn('occtSubshapeWitnessesValidated=false',topology)
        self.assertIn('before.size()!=after.size()',topology)
        self.assertIn('oldBoundary!=input.newBoundary',topology)
        self.assertIn('Sketch topology changed; reassociate',CPP)

    def test_native_regressions_with_saved_reopen_and_undo(self):
        for phrase in ('reviewedSketchBatchOperations()', 'reviewedSketchBatchPersistence()',
                       'reviewedSketchConstraintDimensions()', 'reviewedSketchLongHistoryRecovery()',
                       'prepareReviewedSketchBatch(', 'commitReviewedSketchBatch(',
                       'scene.undo()', 'scene.redo()', 'scene.saveAs(', 'reopened.load(',
                       'reopened.undo()', 'reopened.redo()',
                       'createSavedSceneRecoveryCheckpoint(', 'restoreSavedSceneCheckpointToNewDirectory('):
            with self.subTest(phrase=phrase):self.assertIn(phrase,NATIVE)
        self.assertIn('cadcore_v170_linked_sketch_chain',CMAKE)
        self.assertIn('cadcore_v170_linked_sketch_persistence',CMAKE)

    def test_cmake_and_portable_regression_registration(self):
        for phrase in ('src/core/ReviewedSketchBatch.cpp','src/core/SketchTopologyRevisionPolicy.h',
                       'src/core/SketchBatchReviewPolicy.h',
                       'src/core/SketchDimensionBatch.cpp'):
            self.assertIn(phrase,CMAKE)
        for name in ('sketch_topology_revision_portable_tests.cpp','sketch_batch_review_portable_tests.cpp'):
            self.assertIn(name,PORTABLE)
        self.assertEqual(len(re.findall(r'add_test\s*\(\s*NAME\s+[A-Za-z0-9_]+',CMAKE)),130)

    def test_dimension_solver_is_fully_constrained_and_atomic(self):
        dimension=(ROOT/'src/core/SketchDimensionBatch.cpp').read_text()
        for phrase in ('SketchSolver::solve(sketch)', 'degreesOfFreedom!=0',
                       'constraint.value=dimension.value()', 'solution.solvedPoints',
                       'solution.solvedCircleRadii', 'part->constrainedPolygonDepthMm'):
            self.assertIn(phrase,dimension)
        self.assertNotIn('checkpoint()',dimension)
        self.assertNotIn('setConstrainedSketchBatch(',dimension)

    def test_no_frontend_or_automation_introduced(self):
        self.assertNotIn('pywinauto',REVIEW)
        self.assertNotIn('QMainWindow',REVIEW)
        self.assertNotIn('setDrawingSheetSettings(',REVIEW)
        self.assertNotIn('refreshDrawingSheetSource(',REVIEW)

if __name__=='__main__':unittest.main()
