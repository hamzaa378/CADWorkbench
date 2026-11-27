"""Sprint28 static integration gates. Do NOT conflate with native OCCT tests."""
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[1]

class Sprint28IntegrationContracts(unittest.TestCase):
    def src(self,path):
        file=ROOT/path
        self.assertTrue(file.is_file(),str(file))
        return file.read_text(encoding='utf-8')

    def test_core_native_modules_are_registered(self):
        cmake=self.src('CMakeLists.txt')
        for module in ('OcctTopologyLineageAdapter.cpp','RebuildFailureSceneAdapter.cpp',
                       'EngineeringRevisionSceneAdapter.cpp'):
            self.assertIn('src/core/'+module,cmake)
    def test_real_kernel_ancestry_is_required(self):
        native=self.src('src/core/OcctTopologyLineageAdapter.cpp')
        for guard in ('operation->Modified(source)','operation->Generated(source)',
                      'BRepCheck_Analyzer','hasSubshape(operation.after,shape)',
                      'measure.IsDone()','operation.operation->Shape().IsSame(operation.after)'):
            self.assertIn(guard,native)
        self.assertNotIn('std::rand',native)
    def test_causal_diagnostics_query_saved_features(self):
        native=self.src('src/core/RebuildFailureSceneAdapter.cpp')
        for contract in ('document.find(bodyId)','body->shapeFeatureNodes',
                         'body->shapeFeatureCachedOutputs','repair28::diagnose',
                         'document.linkedBodyImpact','part.drawingSettings.sourceBodyIds'):
            self.assertIn(contract,native)
        self.assertIn('"repair_applied",false',native)
    def test_revision_check_is_read_only_and_scene_aware(self):
        native=self.src('src/core/EngineeringRevisionSceneAdapter.cpp')
        for contract in ('document', 'current.drawingSheetSourceStatus',
                         'review28::assess','lineage28::reviewOcctLineage',
                         'current.shapeFeatureTreeCurrent',
                         'current.linkedBooleanCurrent',
                         '"approval_issued",false'):
            self.assertIn(contract,native)
        self.assertNotIn('saveAs(',native)
        self.assertNotIn('setDrawingSheetSettings(',native)
    def test_portable_suites_are_in_runner(self):
        runner=self.src('tools/run_portable_regressions.py')
        for file in ('topology_lineage_review_portable_tests.cpp',
                     'dependency_repair_advisor_portable_tests.cpp',
                     'engineering_revision_cascade_portable_tests.cpp',
                     'engineering_change_gate_portable_tests.cpp'):
            self.assertIn(file,runner)
    def test_no_gui_files_modified_by_sprint28(self):
        import hashlib,zipfile
        archive=ROOT.parent.parent/'CADWorkbench_v170_Sprint27_AssociativeSketch_BatchRebuild_GitHub_NoUIAutomation_20261121.zip'
        if not archive.is_file():self.skipTest('Prior baseline zip not present in source-only GitHub package')
        with zipfile.ZipFile(archive) as z:
            ui=[p for p in z.namelist() if p.startswith('CADWorkbench/src/ui/') and not p.endswith('/')]
            for path in ui:
                local=ROOT/path.removeprefix('CADWorkbench/')
                # Sprint32 explicitly adds Qt recovery actions to MainWindow.
                if local.name in {'MainWindow.cpp','MainWindow.h'}:
                    self.assertTrue((ROOT/'SPRINT32_CONTINUE_HERE.md').exists())
                    continue
                self.assertEqual(hashlib.sha256(local.read_bytes()).digest(),
                                 hashlib.sha256(z.read(path)).digest())

if __name__=='__main__':unittest.main()
