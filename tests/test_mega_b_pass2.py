"""Independent kernel checks plus source wiring; not native application execution."""
import math
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaBPass2(unittest.TestCase):
    def test_source_wiring(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();assembly=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text();ui=(ROOT/'src/ui/MainWindow.cpp').read_text()
        for token in ('bool prismatic){','staged.addPrismaticJoint(parentRef.partId','!staged.validateCylinderJointAnchors71(error)','Jointed family edits require strict static fit review','type!="Revolute"&&!prismatic'):
            self.assertIn(token,core)
        for token in ('pattern72::arbitraryPlacement','gp_Dir(axis[0],axis[1],axis[2])','p.placementPitchDegrees=layout.pitch','p.placementRollDegrees=layout.roll'):
            self.assertIn(token,assembly)
        self.assertIn('Circular arbitrary axis',ui);self.assertIn('B2CylinderGuideAction',ui)
    def test_independent_kernel_tilt_and_guide(self):
        from OCP.gp import gp_Trsf,gp_Ax1,gp_Pnt,gp_Dir,gp_Vec
        from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder
        from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
        from OCP.BRepAlgoAPI import BRepAlgoAPI_Common
        from OCP.BRepGProp import BRepGProp
        from OCP.GProp import GProp_GProps
        from OCP.BRepAdaptor import BRepAdaptor_Surface
        from OCP.TopExp import TopExp_Explorer
        from OCP.TopAbs import TopAbs_FACE
        from OCP.TopoDS import TopoDS
        from OCP.GeomAbs import GeomAbs_Cylinder
        def props(s):
            p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p
        box=BRepPrimAPI_MakeBox(10,10,10).Shape();members=[box]
        for i in range(1,4):
            tr=gp_Trsf();tr.SetRotation(gp_Ax1(gp_Pnt(0,-50,0),gp_Dir(1,0,0)),i*math.pi/2)
            moved=BRepBuilderAPI_Transform(box,tr,True).Shape();p=props(moved);self.assertAlmostEqual(p.Mass(),1000,places=6)
            center=p.CentreOfMass();self.assertAlmostEqual(center.X(),5,places=6);self.assertAlmostEqual(center.Y(),-50+55*math.cos(i*math.pi/2)-5*math.sin(i*math.pi/2),places=6);self.assertAlmostEqual(center.Z(),55*math.sin(i*math.pi/2)+5*math.cos(i*math.pi/2),places=6)
            for prior in members:
                overlap=BRepAlgoAPI_Common(prior,moved);overlap.Build();self.assertTrue(overlap.IsDone());self.assertAlmostEqual(props(overlap.Shape()).Mass(),0,places=6)
            members.append(moved)
        shaft=BRepPrimAPI_MakeCylinder(4,10).Shape()
        def cylinder(shape):
            exp=TopExp_Explorer(shape,TopAbs_FACE)
            while exp.More():
                surface=BRepAdaptor_Surface(TopoDS.Face_s(exp.Current()),True)
                if surface.GetType()==GeomAbs_Cylinder:return surface.Cylinder()
                exp.Next()
            self.fail('Missing analytic cylinder')
        for xyz,want in [((0,0,20),0),((2,0,20),2)]:
            tr=gp_Trsf();tr.SetTranslation(gp_Vec(*xyz));moved=BRepBuilderAPI_Transform(shaft,tr,True).Shape();c=cylinder(moved);self.assertAlmostEqual(c.Radius(),4);self.assertAlmostEqual(math.hypot(c.Location().X(),c.Location().Y()),want);self.assertAlmostEqual(abs(c.Axis().Direction().Z()),1)
if __name__=='__main__':unittest.main()
