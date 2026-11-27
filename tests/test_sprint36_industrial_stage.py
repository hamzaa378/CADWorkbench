"""Source integration contracts. These cannot substitute for native geometry/UI execution."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
PLAN=(ROOT/'src/core/IndustrialLinearStage36.h').read_text(encoding='utf-8')
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
DOC=(ROOT/'src/core/SceneDocument.cpp').read_text(encoding='utf-8')
NATIVE=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
def method(name):
    return CORE.split('bool SceneDocument::'+name+'(',1)[1].split('\nbool SceneDocument::',1)[0]
class StageIntegration(unittest.TestCase):
    def test_registered(self):
        self.assertIn('src/core/IndustrialLinearStage36.cpp',(ROOT/'CMakeLists.txt').read_text())
        self.assertIn('industrial_linear_stage_36_portable_tests.cpp',(ROOT/'tools/run_portable_regressions.py').read_text())
        for name in ('industrialLinearStage36','sampledAssemblyInterference36','wholeTreePlacement36'):
            self.assertIn(name+'();',NATIVE)
    def test_stage_atomic_after_geometry(self):
        s=method('createIndustrialLinearStage36')
        self.assertEqual(s.count('checkpoint();'),1)
        for token in ('BRepAlgoAPI_Cut cut','BRepAlgoAPI_Fuse fuse','solids!=1','Analytical volume mismatch','sample.drivePrismaticJoint','if(audit.overlaps)','industrialStageRecipe36=receipt36'):
            self.assertLess(s.index(token),s.index('checkpoint();'))
    def test_repeated_parts_and_real_holes(self):
        for t in ('Drilled machine base','Bored end support','Machined carriage','Tooling platen','recessDepth','Tooling pilot conflicts','Drive nut envelope'):
            self.assertIn(t,PLAN)
        s=method('createIndustrialLinearStage36')
        for t in ('staged.makeComponent','staged.insertComponentOccurrence','staged.addPrismaticJoint','staged.addRevoluteJoint','staged.addRigidJoint','staged.setJointMotionKeyframesBatch'):
            self.assertIn(t,s)
    def test_receipt_persistence_and_integrity(self):
        self.assertIn('item.insert("industrial_stage_recipe_36",part.industrialStageRecipe36)',DOC)
        self.assertIn('itemObject.value("industrial_stage_recipe_36")',DOC)
        for t in ('receipt_sha256','receiptDigest36(rec)','signature36(p)!=row.value','External component occurrences or attached children'):
            self.assertIn(t,CORE)
    def test_revision_staging_and_identity(self):
        s=method('reviseIndustrialLinearStage36')
        self.assertEqual(s.count('checkpoint();'),1)
        for t in ('resolveRecipe36(parts_','linkedBodyImpact','detached.createIndustrialLinearStage36','p.id=prior->id','p.componentDefinitionId=prior->componentDefinitionId','p.occurrenceId=prior->occurrenceId','p.drawingSettings=prior->drawingSettings','resolveRecipe36(candidate'):
            self.assertLess(s.index(t),s.index('if(commit){checkpoint();'))
    def test_revision_no_inventory_change(self):
        s=method('reviseIndustrialLinearStage36')
        self.assertIn('dimensions.toolingPlaten!=old.info.dimensions.toolingPlaten',s)
        self.assertIn('revision==QString::fromStdString(old.info.revision)',s)
    def test_checked_pose_review_guards(self):
        s=method('reviewAssemblyPoseChecked36')
        for t in ('staged.reviewAssemblyPose34','audit36(staged.parts_','totalPairs>12000','if(commit&&unsafe)'):
            self.assertLess(s.index(t),s.index('if(commit&&changed){checkpoint();'))
    def test_attachment_atomic(self):
        s=method('placeAssemblyChecked36')
        for t in ('scope.contains(attachParentId)','linkedBodyImpact','staged.rotate','staged.translate','staged.addRigidJoint','audit36(staged.parts_','if(commit&&unsafe)'):
            self.assertLess(s.index(t),s.index('checkpoint();'))
        self.assertEqual(s.count('checkpoint();'),1)
    def test_interference_checks_all_relevant_pairs(self):
        for t in ('!scope.contains(a.id)&&!scope.contains(b.id)','boxes[i].IsOut(boxes[j])','BRepAlgoAPI_Common common','result.candidatePairs>4000','overlap>1e-4'):
            self.assertIn(t,CORE)
        self.assertNotIn('!a.visible',CORE)
    def test_ui_actions(self):
        for t in ('S36LinearStageAction','S36ReviseStageAction','S36PlaceAssemblyAction','S36ToolingPlaten','S36InterfaceSizingReview','S36StageRevisionReview','S36WholeAssemblyPlacement','S36PlacementReview','S36CheckedPose','S36PoseSamples'):
            self.assertIn(t,UI)
    def test_assumption_driven_worksheets(self):
        for t in ('struct Duty','struct Sizing','inline bool size(','struct Tolerances','struct FitReview','inline bool toleranceReview(','f.risk='):
            self.assertIn(t,PLAN)
if __name__=='__main__':unittest.main()
