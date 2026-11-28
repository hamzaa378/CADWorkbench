"""Sprint 24 source contract checks. These are not native Qt/OCCT tests."""
from pathlib import Path
import unittest

ROOT=Path(__file__).resolve().parents[1]
CORE=ROOT / 'src' / 'core'

class Sprint24SourceContracts(unittest.TestCase):
    def test_native_apis_exist_and_cmake_registers_them(self):
        cmake=(ROOT/'CMakeLists.txt').read_text(encoding='utf-8')
        for filename in ('RigidTransferNarrowPhase.h', 'RigidTransferSceneAdapter.cpp',
                         'RevisionEvidenceBinding.h','ChangeReleasePreflight.h',
                         'ChangeReleaseScenePreview.cpp'):
            self.assertTrue((CORE/filename).is_file(),filename)
            self.assertIn('src/core/'+filename,cmake)

    def test_motion_is_read_only_and_uses_exact_geometry(self):
        text=(CORE/'RigidTransferSceneAdapter.cpp').read_text(encoding='utf-8')
        for signal in ('saved.dirty()', 'saved.path().isEmpty()',
                       'BRepExtrema_DistShapeShape', 'BRepAlgoAPI_Common',
                       'BRepBuilderAPI_Transform', 'CONDITIONALLY_CERTIFIED_CLEAR'):
            self.assertIn(signal,text)
        self.assertNotIn('setShapeFeatureTreesBatch',text)
        self.assertNotIn('createManufacturingHandoff',text)

    def test_exact_relative_speed_bound_not_just_endpoint_guess(self):
        source=(CORE/'RigidTransferNarrowPhase.h').read_text(encoding='utf-8')
        for signal in ('relativeSpeed(', 'midpoint(', 'minimumRefinementSeconds',
                       'ReviewRequired','positionalUncertaintyMm',
                       'observations.size()', 'lowerBound('):
            self.assertIn(signal,source)

    def test_actual_previous_revision_bound_before_handoff(self):
        text=(CORE/'ChangeHandoffSceneAdapter.cpp').read_text(encoding='utf-8')
        self.assertIn('assessChangeReleasePreflight(beforeBodies,afterBodies,',text)
        self.assertIn('createRevisionBoundUnissuedHandoff',text)
        binding=(CORE/'ChangeReleasePreflight.h').read_text(encoding='utf-8')
        self.assertIn('sameRevisionInventory(actualPrevious,job.baseline)',binding)
        self.assertIn('sameRevisionInventory(actualPreviousSheets,job.oldSheets)',binding)
        self.assertIn('sameRevisionInventory(actualCurrent,job.current)',binding)
        self.assertIn('sameRevisionInventory(actualCurrentSheets,job.currentSheets)',binding)

    def test_read_only_preflight_never_exports_or_grants_approval(self):
        text=(CORE/'ChangeReleaseScenePreview.cpp').read_text(encoding='utf-8')
        self.assertIn('readyForUnissuedHandoff',text)
        self.assertIn('manufacturing_approval_issued',text)
        self.assertNotIn('createManufacturingHandoff',text)
        self.assertNotIn('createRevisionBoundUnissuedHandoff',text)

    def test_shared_revision_binding_used_in_exporter(self):
        text=(CORE/'ManufacturingReleaseSceneAdapter.cpp').read_text(encoding='utf-8')
        self.assertIn('#include "RevisionEvidenceBinding.h"',text)
        self.assertIn('production::sameRevisionInventory(liveBodies,sourceEvidence.current)',text)

    def test_previous_ui_source_untouched_and_no_gui_automation(self):
        ui=ROOT/'src'/'ui'
        # S49 separates new tools from the large historical MainWindow translation unit.
        self.assertTrue((ui/'EngineeringFoundations49.cpp').is_file())
        self.assertEqual(14,len(list(ui.rglob('*.cpp')))+len(list(ui.rglob('*.h'))))
        self.assertFalse((ROOT/'automation').exists())
        self.assertFalse((ROOT/'RUN_SPRINT18_ENGINEERING_WINDOWS.ps1').exists())

if __name__=='__main__':unittest.main()
