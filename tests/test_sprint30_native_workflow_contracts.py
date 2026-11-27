"""Sprint30 static source-contract assertions, NOT Windows native compilation."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Sprint30Contracts(unittest.TestCase):
    def source(self,name):return (ROOT/name).read_text(encoding='utf-8')
    def test_native_sources_registered(self):
        cmake=self.source('CMakeLists.txt')
        for name in ('SavedEngineeringWorkflows30.cpp','ManualTopologyReselect30.cpp',
                     'SceneRecoveryJournal30.cpp', 'LargeDocumentLoadPreflight30.cpp'):
            with self.subTest(file=name):self.assertIn('src/core/'+name,cmake)
    def test_saved_constraint_bridge_real_document(self):
        source=self.source('src/core/SavedEngineeringWorkflows30.cpp')
        for keyword in ('liveArticulatedJointDefinitions()',
                        'previewLiveArticulatedTrajectory(', 'BRepCheck_Analyzer',
                        'continuous_motion_certified",false', 'saved_source_current',
                        'buildSavedDrawingSvgBatch(', 'auditFoldedSheetRefoldGeometry(',
                        'buildLinkedFlatDevelopmentSet(', 'sheet30::inspect('):
            with self.subTest(keyword=keyword):self.assertIn(keyword,source)
        self.assertNotIn('commitLiveArticulatedCoordinatesChecked(',source)
        self.assertNotIn('refreshDrawingSheetSource(',source)
        self.assertNotIn('editFoldedSheetMetal(',source)
    def test_manual_rebinding_explicit_and_witnessed(self):
        source=self.source('src/core/ManualTopologyReselect30.cpp')
        for keyword in ('explicitlySelectedByEngineer', 'TopExp_Explorer',
                        'BRepExtrema_DistShapeShape', 'maxDistanceMm',
                        'live_feature_references_changed",false'):
            with self.subTest(keyword=keyword):self.assertIn(keyword,source)
    def test_journal_is_always_separate_and_atomic(self):
        source=self.source('src/core/SceneRecoveryJournal30.cpp')
        for keyword in ('verifySavedSceneRecoveryCheckpoint(',
                        'source!=QFileInfo(saved.path()).absoluteFilePath()',
                        'journalPath==saved.path()', 'journal30::append(',
                        'QSaveFile out(journalPath)', 'out.setDirectWriteFallback(false)',
                        'active_cad_document_changed",false'):
            with self.subTest(keyword=keyword):self.assertIn(keyword,source)
    def test_bounded_file_preflight(self):
        source=self.source('src/core/LargeDocumentLoadPreflight30.cpp')
        for keyword in ('file.read(1024*1024)', 'cancelled()',
                        'large30::acceptChunk', 'lastModified()',
                        'load_performed",false'):
            with self.subTest(keyword=keyword):self.assertIn(keyword,source)
    def test_five_new_portable_suites_registered(self):
        runner=self.source('tools/run_portable_regressions.py')
        for name in ('incremental_regeneration_30', 'revision_journal_30',
                     'sheet_metal_workflow_30', 'drawing_reassociation_30',
                     'large_document_load_30'):
            with self.subTest(name=name):self.assertIn(name+'_portable_tests.cpp',runner)
if __name__=='__main__':unittest.main()
