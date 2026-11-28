"""Source-level assertions only, separate from new native subcase."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8')
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
class CompositionContract(unittest.TestCase):
    def test_snapshot_transaction(self):
        body=CORE.split('bool SceneDocument::insertAssemblySnapshot47(',1)[1].split('bool motionRigidScope47(',1)[0]
        for x in ('source.liveRigidMates_','source.liveArticulatedJoints_','composition47::forest','ids.value(p.assemblyJointParentBodyId)','q.occurrenceId=newId()','composition47::rotate','q.jointMotionKeyframes=p.jointMotionKeyframes','audit36(staged.parts_,scope','if(audit.overlaps)return fail','if(commit){checkpoint();parts_=std::move(staged.parts_);}'):self.assertIn(x,body)
        for x in ('q.frameMemberRecipe41=','q.hasDrawingSettings=','q.hasShapeFeatureTree=','q.geometryToken=p.geometryToken'):self.assertNotIn(x,body)
    def test_schedule_and_pose_guards(self):
        body=CORE.split('bool SceneDocument::compileSceneMotion47(',1)[1].split('bool SceneDocument::createConveyorMachine46(',1)[0]
        for x in ('composition47::schedule','motionRigidScope47(staged','for(double seconds:plan.reviewTimes)','sample.evaluateAssemblyMotionStudy','audit36(sample.parts_','if(audit.overlaps)return fail','if(commit&&!setJointMotionKeyframesBatch','if(commit&&staged.canUndo())'):self.assertIn(x,body)
    def test_new_ui_actions_and_review(self):
        self.assertIn('{"Compose",{snapshot47,sceneSchedule47,anchoredMotion49,scenePose47}}',UI)
        for x in ('S47AssemblySnapshotDialog','S47SceneMotionDialog','S47ScenePoseReview','insertAssemblySnapshot47(source','compileSceneMotion47(times,ratios,false','compileSceneMotion47(times,ratios,true','revision!=document_.documentRevisionSerial()','apply->setEnabled(false)'):self.assertIn(x,UI)
    def test_native_subcase(self):
        t=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text(encoding='utf-8')
        for x in ('assemblyComposition47();','overlap rejects entire module','cross-root physical motion','composition and schedule reopen','47-solid composed cell'):self.assertIn(x,t)
if __name__=='__main__':unittest.main()
