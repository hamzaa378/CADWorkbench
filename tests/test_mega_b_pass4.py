import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaBPass4Contracts(unittest.TestCase):
    def test_adaptive_whole_scene_paths(self):
        src=(ROOT/'src/core/SceneDocument.cpp').read_text(encoding='utf-8')
        for name,end in [('reviewAdaptiveMotionClearance75','reviewAdaptiveLiveClearance75'),('reviewAdaptiveLiveClearance75','setDrawingSheetSettings')]:
            block=src.split('bool SceneDocument::'+name,1)[1].split('bool SceneDocument::'+end,1)[0]
            for token in ('26000','inspectAssemblyFit','motion::scanAdaptive','intervalsWithoutClearanceProof','!p.isSurfaceBody'):
                self.assertIn(token,block)
            self.assertNotIn('checkpoint()',block)
    def test_repair_and_refresh_before_commit(self):
        src=(ROOT/'src/core/SceneDocument.cpp').read_text(encoding='utf-8').split('bool SceneDocument::reviewEditableMultiLoop70',1)[1].split('bool SceneDocument::addConstrainedPolygonExtrusion',1)[0]
        for token in ('anchor75::uniqueSameAxis','anchor75::rebind','rigidAnchorValid74','reviewRigidSubassemblyPattern74','inspectAssemblyFit','approval(finished','checkpoint()'):
            self.assertIn(token,src)
        self.assertLess(src.index('reviewRigidSubassemblyPattern74'),src.index('approval(finished'))
        self.assertLess(src.index('approval(finished'),src.index('checkpoint()'))
    def test_nested_resize_guard(self):
        src=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text(encoding='utf-8').split('bool SceneDocument::reviewRigidSubassemblyPattern74',1)[1].split('bool SceneDocument::reviewComponentSynchronization48',1)[0]
        for token in ('staged.eraseMany(removed','r.count=count','subpattern74::validate(staged.parts_','audit36(staged.parts_','if(!existing.contains(n))'):
            self.assertIn(token,src)
        self.assertLess(src.index('subpattern74::validate(staged.parts_'),src.index('if(commit){checkpoint()'))
if __name__=='__main__': unittest.main()
