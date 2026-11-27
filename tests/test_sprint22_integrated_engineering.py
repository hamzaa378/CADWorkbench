"""Sprint 22 backend source contracts. No Qt/OpenCascade compilation or GUI use."""
from pathlib import Path
import unittest
import re
ROOT=Path(__file__).resolve().parents[1]
CORE=ROOT/'src/core'

class Sprint22EngineeringSourceContracts(unittest.TestCase):
    def text(self,name):return (CORE/name).read_text(encoding='utf-8')

    def test_native_brep_detached_not_document_mutation(self):
        code=self.text('DetachedOcctFeatureRebuild.cpp')
        for token in ('BRepBuilderAPI_Copy','BRepCheck_Analyzer','BRepExtrema_DistShapeShape',
                      'validateUniqueBrepWitnesses(', 'stageDetachedFeatureArtifacts<',
                      'preservedWitnesses','detachedCopy('):self.assertIn(token,code)
        self.assertNotIn('SceneDocument::',code)
        self.assertNotIn('checkpoint()',code)

    def test_rebuild_has_real_artifacts_and_atomic_stage(self):
        code=self.text('DetachedFeatureArtifactBuild.h')
        for token in ('FeatureArtifact<T>','std::map<std::string,T> rebuilt','ArtifactInspector<T>',
                      'stageFeatureRebuild(', '*out=std::move(completed)'):self.assertIn(token,code)
        self.assertNotIn('std::system(',code)

    def test_joint_adapter_checks_saved_part_and_keyframe_speeds(self):
        code=self.text('ArticulatedMotionSceneAdapter.cpp')
        for token in ('start.find(', 'end.find(', 'BRepBndLib::Add(',
                      'assemblyJointParentBodyId','jointMotionKeyframes',
                      'assessArticulatedMotionSafety(', 'BRepExtrema_DistShapeShape',
                      'BRepAlgoAPI_Common', 'exact_occt_collision_verified',
                      'boundAssumptionsIndependentlyConfirmed'):self.assertIn(token,code)

    def test_curved_motion_safety_gate_requires_limits(self):
        code=self.text('ArticulatedMotionSafetyGate.h')
        for token in ('maximumReachMm','maximumSpeedPerSecond','conservativeGapLowerBoundMm',
                      'sourceEndpointGapMm','destinationEndpointGapMm','reviewedPairs',
                      'std::max({-envelope','Body identity changed'):
            self.assertIn(token,code)

    def test_package_uses_actual_saved_model_records(self):
        code=self.text('ManufacturingReleaseSceneAdapter.cpp')
        # Sprint 24 replaces the duplicated local identical(...) comparison
        # with a shared, stricter duplicate-safe source revision validator.
        for token in ('collectProductionRevisionInventories(',
                      'production::sameRevisionInventory(liveBodies',
                      'production::sameRevisionInventory(liveSheets',
                      'prepareUnissuedReleaseReview(',
                      'createManufacturingHandoffWithReview('):self.assertIn(token,code)
        binding=self.text('RevisionEvidenceBinding.h')
        self.assertIn('sameRevisionInventory(',binding)
        self.assertIn('sameRevisionRecord(',binding)

    def test_handoff_review_file_is_inside_verified_inventory(self):
        src=self.text('ManufacturingHandoff.cpp')
        stage=src.index('stageFile(staged,"engineering_review_UNISSUED.json"')
        inventory=src.index('QJsonArray files;')
        manifest=src.index('manifest.insert("files",files)')
        self.assertLess(stage,inventory)
        self.assertLess(inventory,manifest)
        self.assertIn('UNISSUED_REVIEW_ONLY',src)
        self.assertIn('source.absoluteFilePath()',src)
        self.assertIn('parent.rename(transient,packageName)',src)

    def test_no_release_authentication_claim(self):
        code=self.text('ManufacturingReleaseReview.h')
        self.assertIn('snapshot_digest_is_cryptographic',code)
        self.assertIn('UNISSUED_REVIEW_ONLY',code)
        self.assertIn('native_occt_and_manual_signoff_required',code)
        self.assertIn('MeasurementProvenance',code)
        self.assertIn('IndependentReview',code)

    def test_registration_preserves_native_inventory(self):
        cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
        for path in ('DetachedOcctFeatureRebuild.cpp','ArticulatedMotionSceneAdapter.cpp',
                     'ManufacturingReleaseSceneAdapter.cpp','ManufacturingHandoff.cpp'):
            self.assertIn('src/core/'+path,cmake)
        self.assertEqual(len(re.findall(r'\badd_test\s*\(',cmake)),130)

    def test_portable_regressions_covers_all_four(self):
        source=(ROOT/'tools/run_portable_regressions.py').read_text(encoding='utf-8')
        for name in ('detached_feature_artifact_portable_tests.cpp',
                     'articulated_motion_safety_portable_tests.cpp',
                     'manufacturing_release_review_portable_tests.cpp',
                     'sprint22_engineering_stress_portable_tests.cpp'):
            self.assertTrue((ROOT/'tests'/name).exists())
            self.assertIn(name,source)

if __name__=='__main__':unittest.main()
