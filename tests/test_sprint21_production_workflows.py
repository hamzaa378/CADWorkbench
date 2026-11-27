"""Sprint 21 source contract tests; never claim native Qt/OpenCascade build."""
from pathlib import Path
import re
import unittest

ROOT=Path(__file__).resolve().parents[1]
CORE=ROOT/'src/core'

class Sprint21ProductionWorkflows(unittest.TestCase):
    def test_real_scene_document_adapters(self):
        c=(CORE/'ProductionChangeSceneAdapter.cpp').read_text(encoding='utf-8')
        motion=(CORE/'AssemblyTrajectorySceneAdapter.cpp').read_text(encoding='utf-8')
        for x in ('doc.parts()', 'doc.drawingSheetSourceStatus(', 'p.hasLinkedBoolean',
                  'p.interleavedSteps','p.linkedFoldedFlatSourceId',
                  'part.featureInspectionNotes', 'drawingFingerprint(', 'analyzeProductionChange('):
            self.assertIn(x,c)
        for x in ('doc.find(id)', 'BRepBndLib::Add(', 'assessAssemblyTrajectoryRisk(',
                  'pureTranslationConfirmed','start.dirty()', 'end.dirty()'):
            self.assertIn(x,motion)

    def test_no_ui_changes_or_build_target_replacement(self):
        cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
        for name in ('ProductionChangeImpact.h','ProductionChangeSceneAdapter.cpp',
                     'AssemblyTrajectoryRisk.h','AssemblyTrajectorySceneAdapter.cpp',
                     'ProductionWorkOrderGate.h'):
            self.assertIn('src/core/'+name,cmake)
        self.assertEqual(len(re.findall(r'\badd_test\s*\(',cmake)),130)

    def test_source_revision_gates_and_independent_evidence(self):
        change=(CORE/'ProductionChangeImpact.h').read_text(encoding='utf-8')
        gate=(CORE/'ProductionWorkOrderGate.h').read_text(encoding='utf-8')
        for token in ('geometryToken','metadataToken','revisionNotAdvanced',
                      'affectedDrawingSheets','contentToken','blockingIssues'):
            self.assertIn(token,change)
        for token in ('reviewRevisionBoundHoleMeasurements(', 'planBendProcess(',
                      'assessThermalFitRange(', 'assessDrawingReviewReadiness(',
                      'designReviews', 'Unrequested evidence', 'savedSheets'):
            self.assertIn(token,gate)

    def test_continuous_motion_requires_authored_assumption(self):
        code=(CORE/'AssemblyTrajectoryRisk.h').read_text(encoding='utf-8')
        self.assertIn('analyzeLinearBoxSweep(',code)
        self.assertIn('constantExtent(',code)
        self.assertIn('earliestAabbContactSeconds',code)
        self.assertIn('maximumPositionDeviationMm',code)
        source=(CORE/'AssemblyTrajectorySceneAdapter.cpp').read_text(encoding='utf-8')
        self.assertIn('!pureTranslationConfirmed',source)
        self.assertNotIn('checkpoint()',source)
        self.assertNotIn('parts_=',source)

    def test_portable_runner_registers_all_new_suites(self):
        runner=(ROOT/'tools/run_portable_regressions.py').read_text(encoding='utf-8')
        for name in ('production_change_impact_portable_tests.cpp',
                     'assembly_trajectory_risk_portable_tests.cpp',
                     'production_work_order_gate_portable_tests.cpp'):
            self.assertIn(name,runner)
            self.assertTrue((ROOT/'tests'/name).is_file())

if __name__=='__main__':unittest.main()
