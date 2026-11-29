import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaAPass2(unittest.TestCase):
    def test_wiring(self):
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text();core=(ROOT/'src/core/SceneDocument.cpp').read_text()
        for key in ('A2SketchBatchAction','A2RebindProfileAction','A2MultiLoopCanvasAction','prepareReviewedSketchBatch(document_,edits','commitReviewedSketchBatch(document_,edits','arc.midpointId==center','spline.control1PointId==center','explicit bore correspondence'):
            self.assertIn(key,ui)
        for key in ('const SketchPlane savedPlane=part->constrainedPolygonPlane','multiloop69::fullCut','multiloop69::positiveWeb','TopExp::MapShapes(working,TopAbs_EDGE,outerMap)'):
            self.assertIn(key,core)
    def test_independent_boundary_clearance(self):
        from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder
        from OCP.BRepExtrema import BRepExtrema_DistShapeShape
        from OCP.BRep import BRep_Builder
        from OCP.TopoDS import TopoDS_Compound
        from OCP.TopExp import TopExp_Explorer
        from OCP.TopAbs import TopAbs_EDGE
        from OCP.gp import gp_Pnt,gp_Ax2,gp_Dir
        from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
        def edges(shape):
            result=TopoDS_Compound();builder=BRep_Builder();builder.MakeCompound(result)
            exp=TopExp_Explorer(shape,TopAbs_EDGE)
            while exp.More():builder.Add(result,exp.Current());exp.Next()
            return result
        def dist(a,b):
            result=BRepExtrema_DistShapeShape(edges(a),edges(b));self.assertTrue(result.IsDone());self.assertGreater(result.NbSolution(),0);return result.Value()
        box=BRepPrimAPI_MakeBox(40,30,10).Shape()
        def cutout(x,y):return BRepPrimAPI_MakeBox(gp_Pnt(x,y,0),5,5,10).Shape()
        self.assertAlmostEqual(dist(box,cutout(5,5)),5,places=6)
        self.assertAlmostEqual(dist(box,cutout(0,5)),0,places=6)
        def cylinder(x,y):return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(x,y,0),gp_Dir(0,0,1)),2,10).Shape()
        self.assertAlmostEqual(dist(box,cylinder(2,10)),0,places=6)
        self.assertAlmostEqual(dist(box,cylinder(3,10)),1,places=6)
        cut=BRepAlgoAPI_Cut(box,cutout(5,5));cut.Build();self.assertTrue(cut.IsDone())
        self.assertAlmostEqual(dist(cut.Shape(),cutout(10,5)),0,places=6)
        self.assertAlmostEqual(dist(cut.Shape(),cutout(10.01,5)),.01,places=6)
if __name__=='__main__':unittest.main()
