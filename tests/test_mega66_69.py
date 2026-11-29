import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaA(unittest.TestCase):
    def test_actual_core_and_ui_wiring(self):
        surface=(ROOT/'src/core/SurfaceModeling.cpp').read_text();ui=(ROOT/'src/ui/MainWindow.cpp').read_text();core=(ROOT/'src/core/SceneDocument.cpp').read_text()
        for token in ('endpointIssues','makeFaceBoundaryPatch66','BRepBuilderAPI_Copy copy','wires!=1','makeBoundaryPatch64(edges,result,error)'):self.assertIn(token,surface)
        for token in ('S66FaceBoundaryAction','S67EditProfileParametersAction','S67ReferenceOrder','affected.removeAll(id)','serial!=document_.documentRevisionSerial()'):self.assertIn(token,ui)
        self.assertIn('recoverUnchangedStraightEdge68(prior->shape,current->shape,ref.edgeIndex,&index,error)',core)
        self.assertIn('trackedProfileGeometry61(*this,*owner,error)',core)
        self.assertIn('if(encoded==owner->profileFeature61)',core)
    def test_native_tests_remain_registered(self):
        a=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text();s=(ROOT/'tests/surface_modeling_tests.cpp').read_text()
        self.assertIn('sweepPathRecovery68();',a);self.assertIn('S69 unchanged edit preserves revision',a);self.assertIn('S66 single-edge circular boundary',s)
    def test_independent_occt_planar_copy(self):
        # Independent geometry reference: this does not invoke CADWorkbench.
        from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace,BRepBuilderAPI_Copy
        from OCP.BRepTools import BRepTools
        from OCP.BRepCheck import BRepCheck_Analyzer
        from OCP.BRepGProp import BRepGProp
        from OCP.GProp import GProp_GProps
        from OCP.gp import gp_Circ,gp_Ax2,gp_Pnt,gp_Dir
        import math
        for radius in (0.5,2,10,100):
            face=BRepBuilderAPI_MakeFace(BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0,0,0),gp_Dir(0,0,1)),radius)).Edge()).Wire()).Face()
            wire=BRepTools.OuterWire_s(face);self.assertTrue(wire.Closed() and BRepCheck_Analyzer(wire).IsValid())
            copy=BRepBuilderAPI_Copy(face,True,False);self.assertTrue(copy.IsDone());self.assertFalse(copy.Shape().IsSame(face));self.assertTrue(BRepCheck_Analyzer(copy.Shape()).IsValid())
            g=GProp_GProps();BRepGProp.SurfaceProperties_s(copy.Shape(),g);self.assertAlmostEqual(g.Mass(),math.pi*radius**2,places=7)
if __name__=='__main__':unittest.main()
