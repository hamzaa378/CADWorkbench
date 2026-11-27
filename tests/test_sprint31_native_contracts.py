"""Source-contract checks. These DO NOT compile native Qt/OCCT adapters."""
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]

class Sprint31NativeContracts(unittest.TestCase):
    def source(self,path):return (ROOT/path).read_text(encoding='utf8')

    def test_adapter_registration(self):
        cmake=self.source('CMakeLists.txt')
        for name in ('ReviewedTopologyCommit31.cpp','DetachedAutosave31.cpp'):
            self.assertIn('src/core/'+name,cmake)

    def test_topology_reselection_operates_on_feature_input_not_final_body(self):
        source=self.source('src/core/ReviewedTopologyCommit31.cpp')
        for token in ('shapeFeatureBase','rebuildShapeFeatureTree(',
                      'BRepExtrema_DistShapeShape','captureStableEdgeAnchor(',
                      'capturePlanarFaceAnchor(', 'previewShapeFeatureTreesBatch(',
                      'commitReviewedFeatureTreesBatch(',
                      'documentRevisionSerial()', 'acknowledgedAnnotations'):
            with self.subTest(token=token):self.assertIn(token,source)
        self.assertNotIn('setShapeFeatureTree(',source)

    def test_autosave_is_detached_and_atomic(self):
        source=self.source('src/core/DetachedAutosave31.cpp')
        for token in ('SceneDocument detached=live','detached.saveAs(destination',
                      'QSaveFile manifest(journalPath)', 'setDirectWriteFallback(false)',
                      'verifiedFile(', 'snapshot_of_unsaved_edits',
                      'QObject::connect(', 'documentRevisionSerial()',
                      'live_document_changed",false'):
            with self.subTest(token=token):self.assertIn(token,source)
        self.assertNotIn('live.saveAs(',source)

    def test_new_portable_suites(self):
        runner=self.source('tools/run_portable_regressions.py')
        for suite in ('atomic_regeneration_31','drawing_cascade_31','autosave_policy_31','autosave_journal_31'):
            self.assertIn(suite+'_portable_tests.cpp',runner)

    def test_retain_last_verified_ui(self):
        import zipfile,hashlib
        archive=ROOT.parent.parent/'CADWorkbench_v170_Sprint30_AssociativeEngineering_Runtime_GitHub_NoUIAutomation_20261122.zip'
        if not archive.exists():self.skipTest('Comparison archive not present in installed source tree')
        with zipfile.ZipFile(archive) as z:
            for path in sorted((ROOT/'src/ui').glob('*')):
                # Sprint32's explicit recovery UX changes MainWindow only.
                if path.is_file() and path.name not in {"MainWindow.cpp", "MainWindow.h"}:
                    with self.subTest(file=path.name):
                        self.assertEqual(hashlib.sha256(path.read_bytes()).digest(),
                            hashlib.sha256(z.read('CADWorkbench/src/ui/'+path.name)).digest())
if __name__=='__main__':unittest.main()
