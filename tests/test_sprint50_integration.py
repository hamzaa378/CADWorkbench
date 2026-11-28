"""Source contracts only. Native compilation and UI execution remain separate."""
import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[1]
C=(R/'src/core/IndustrialLinearStage36.cpp').read_text()
U=(R/'src/ui/EngineeringFoundations49.cpp').read_text()
M=(R/'src/ui/MainWindow.cpp').read_text()
class Integration(unittest.TestCase):
    def test_link_pose(self):
        scope=C.split('bool SceneDocument::reviewLinkedPose50(',1)[1].split('bool SceneDocument::createConveyorMachine46(',1)[0]
        for token in ('relations49::resolve','motionRigidScope47(*this,&issue,&moving)','staged.parts_=parts_','staged.solveAssemblyPose','audit36(staged.parts_,scope','if(audit.overlaps)return fail','if(commit&&!targets.isEmpty()){checkpoint();','Saved tracks unchanged'):
            self.assertIn(token,scope)
        self.assertNotIn('setJointMotionKeyframes',scope)
        self.assertIn('S50LinkedPoseDialog',U)
        self.assertIn('document_.reviewLinkedPose50(links,wanted,false',U)
        self.assertIn('document_.reviewLinkedPose50(links,reviewedRoots,true',U)
    def test_configuration_handoff(self):
        self.assertIn('if(ok){++passing;candidates.append(proposed)',U)
        self.assertIn('serial!=document_.documentRevisionSerial()',U)
        self.assertIn('selected=candidates[i];d.accept()',U)
        self.assertIn('previewConfigurationSweep49(readRows(),&dialog)',M)
        self.assertIn('Configuration loaded into worksheet. Preview actual geometry again before applying.',M)
    def test_pocket(self):
        self.assertIn('cad::machining50::pocket(f,&plan,&why)',U)
        self.assertIn('S50PocketAction',M)
        self.assertIn('facing49,pocket50,contour52,exportBomAction',M)
        self.assertIn('neutral49::audit', (R/'src/core/NeutralPocket50.h').read_text())
    def test_drawing_diagnostics(self):
        s=M.split('connect(diagnose,&QPushButton::clicked,&dialog',1)[1].split('connect(repair,&QCheckBox::toggled',1)[0]
        for token in ('apply->setEnabled(false)','selectedCount>12','drawingSheetSourceStatus(id)','reviewDrawingRepair49({id},false','reviewDrawingRefresh48({id},false','staleAnnotationIds','No sheet changed'):
            self.assertIn(token,s)
    def test_native_subcase(self):
        s=(R/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('S50 linked preview detached','S50 direct follower rejected','S50 follower limit rollback','S50 cross-root static target','S50 linked pose leaves saved tracks untouched','S50 linked pose undo redo','S50 linked pose reopen'):
            self.assertIn(token,s)
if __name__=='__main__':unittest.main()
