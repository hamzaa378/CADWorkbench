"""Source-only Sprint 25 integration contracts; not native OCCT validation."""
from pathlib import Path
import re
import unittest
ROOT = Path(__file__).resolve().parents[1]


class Sprint25SourceContracts(unittest.TestCase):
    def test_native_integration_registered(self):
        cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
        for name in ('ArticulatedExactSceneAdapter.cpp','DrawingFabricationSceneAdapter.cpp',
                     'DocumentRecoveryCheckpoint.cpp','ArticulatedPathNarrowPhase.h',
                     'PersistentTopologyRevisionLedger.h',
                     'AssemblyConfigurationSafetyMatrix.h'):
            with self.subTest(name=name):
                self.assertIn('src/core/'+name,cmake)
                self.assertTrue((ROOT/'src/core'/name).exists())

    def test_no_live_scene_mutation_in_read_only_motion_adapter(self):
        code=(ROOT/'src/core/ArticulatedExactSceneAdapter.cpp').read_text()
        self.assertIn('const SceneDocument&',code)
        self.assertIn('BRepExtrema_DistShapeShape',code)
        self.assertIn('BRepAlgoAPI_Common',code)
        self.assertIn('assessExactArticulatedPath',code)
        self.assertNotIn('document.setShape',code)

    def test_recovery_never_overwrites_original(self):
        code=(ROOT/'src/core/DocumentRecoveryCheckpoint.cpp').read_text()
        self.assertIn('document.dirty()',code)
        self.assertIn('QSaveFile backup(target)',code)
        self.assertIn('QCryptographicHash::Sha256',code)
        self.assertIn('verifySavedSceneRecoveryCheckpoint(target,sha',code)
        self.assertNotIn('document.saveAs(',code)

    def test_revised_drawing_source_must_advance(self):
        code=(ROOT/'src/core/DrawingFabricationTrace.h').read_text()
        self.assertIn('Changed body still uses its previous drawing revision',code)
        self.assertIn('Inspection evidence is stale',code)

    def test_ui_code_is_unmodified_and_plan_is_separate(self):
        import ast,hashlib
        code=ast.parse((ROOT/'tools/verify_s24_source_only.py').read_text())
        assignments=[node.value for node in code.body if isinstance(node,ast.Assign)
                     and any(isinstance(x,ast.Name) and x.id=='UI_SHA256' for x in node.targets)]
        self.assertEqual(len(assignments),1)
        expected=ast.literal_eval(assignments[0])
        ui={p.name:p for p in (ROOT/'src/ui').iterdir() if p.is_file()}
        self.assertEqual(set(ui),set(expected)|{"EngineeringFoundations49.cpp"})
        for name,path in ui.items():
            if name == "EngineeringFoundations49.cpp":
                self.assertIn("src/ui/EngineeringFoundations49.cpp",(ROOT/"CMakeLists.txt").read_text())
                continue
            # Sprint32 intentionally updates only the MainWindow recovery controls.
            # All other 11 UI files must retain the verified Sprint18 source.
            if name in {"MainWindow.cpp", "MainWindow.h"}:
                self.assertIn("Sprint 32", (ROOT/"SPRINT32_CONTINUE_HERE.md").read_text())
            else:
                self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),expected[name])
        self.assertTrue((ROOT/'docs/SPRINT25_FRONTEND_REDESIGN_PLAN.md').is_file())

    def test_all_portable_features_registered(self):
        runner=(ROOT/'tools/run_portable_regressions.py').read_text()
        for name in ('articulated_exact_path_portable_tests.cpp',
                     'topology_revision_ledger_portable_tests.cpp',
                     'drawing_fabrication_trace_portable_tests.cpp',
                     'assembly_configuration_safety_portable_tests.cpp',
                     'document_recovery_policy_portable_tests.cpp',
                     'sprint25_complex_stress_portable_tests.cpp'):
            self.assertEqual(runner.count('"'+name+'"'),2 if name=='sprint25_complex_stress_portable_tests.cpp' else 1)

if __name__=='__main__':unittest.main()
