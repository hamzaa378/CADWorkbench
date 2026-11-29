"""Source wiring plus independent exact-kernel geometry tests, not native UI evidence."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]

class MegaAPass3(unittest.TestCase):
    def test_wiring(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();ui=(ROOT/'src/ui/MainWindow.cpp').read_text();native=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('constrained-multi-loop-extrusion-v1','assignMultiLoops70','decodeMultiLoops70','Single-profile sketch batch cannot edit multi-loop history','staged.reviewDrawingRepair49(repairOwners,true','multiloop69::sameVolumeOverlap','exact68::uniqueArcMatch','builder.buildMultiLoopSketch60(loops,boundaries,depth,plane,output,error)'):
            self.assertIn(token,core)
        for token in ('A3MultiLoopCoordinatesAction','A3EditMultiLoopAction','document_.commitEditableMultiLoop70','document_.reviewEditableMultiLoop70','Affected drawings'):
            self.assertIn(token,ui)
        for token in ('A3 linked cutouts preserved','A3 atomic geometry and unissued drawing refresh','A3 equal volume different hole rejected transactionally'):
            self.assertIn(token,native)
    def test_independent_geometry_and_overlap(self):
        from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox
        from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Common
        from OCP.BRepGProp import BRepGProp
        from OCP.GProp import GProp_GProps
        from OCP.BRepCheck import BRepCheck_Analyzer
        from OCP.gp import gp_Pnt
        def volume(s):
            props=GProp_GProps();BRepGProp.VolumeProperties_s(s,props);return props.Mass()
        def build(depth,x=5,w=5,z=0):
            outer=BRepPrimAPI_MakeBox(gp_Pnt(0,0,z),40,30,depth).Shape()
            for a,b,c,d in [(x,5,w,5),(20,10,10,10)]:
                cutter=BRepPrimAPI_MakeBox(gp_Pnt(a,b,z),c,d,depth).Shape()
                op=BRepAlgoAPI_Cut(outer,cutter);op.Build();self.assertTrue(op.IsDone());outer=op.Shape()
            self.assertTrue(BRepCheck_Analyzer(outer).IsValid());return outer
        original=build(10);derived=build(4,z=15);modified=build(12,w=8);modified_derived=build(4,w=8,z=15)
        for shape,expected in [(original,10750),(derived,4300),(modified,12720),(modified_derived,4240)]:self.assertAlmostEqual(volume(shape),expected,places=5)
        moved=build(12,x=7,w=8);self.assertAlmostEqual(volume(modified),volume(moved),places=6)
        intersect=BRepAlgoAPI_Common(modified,moved);intersect.Build();self.assertTrue(intersect.IsDone());self.assertAlmostEqual(volume(modified)-volume(intersect.Shape()),120,places=5)
        same=BRepAlgoAPI_Common(modified,build(12,w=8));same.Build();self.assertTrue(same.IsDone());self.assertAlmostEqual(volume(same.Shape()),volume(modified),places=5)

if __name__=='__main__':unittest.main()
