from OCP.gp import gp_Pnt,gp_Dir,gp_Vec,gp_Ax2,gp_Ax3,gp_Trsf,gp_Pln
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace
from OCP.GC import GC_MakeArcOfCircle
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Splitter
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.TopAbs import TopAbs_SOLID, TopAbs_FACE
from OCP.TopExp import TopExp_Explorer
from OCP.BRepBuilderAPI import BRepBuilderAPI_Sewing
from OCP.TopTools import TopTools_ListOfShape
import math,json

def volume(s):
 p=GProp_GProps(); BRepGProp.VolumeProperties_s(s,p);return p.Mass()
def area(s):
 p=GProp_GProps(); BRepGProp.SurfaceProperties_s(s,p);return p.Mass()
def count(s,t):
 e=TopExp_Explorer(s,t); n=0
 while e.More():n+=1;e.Next()
 return n
def cut(a,b):
 c=BRepAlgoAPI_Cut(a,b);c.SetNonDestructive(True);c.Build();assert c.IsDone();o=c.Shape();assert BRepCheck_Analyzer(o).IsValid() and count(o,TopAbs_SOLID)==1;return o
stock=BRepPrimAPI_MakeBox(gp_Pnt(0,0,-10),50,40,10).Shape();initial=volume(stock)
plunge=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(10,10,-2),gp_Dir(0,0,1)),3,3).Shape();stock=cut(stock,plunge);after_plunge=volume(stock)
a1,b1,b2,a2=[gp_Pnt(x,y,-2) for x,y in [(10,13),(30,13),(30,7),(10,7)]]
end=GC_MakeArcOfCircle(b1,gp_Pnt(33,10,-2),b2);begin=GC_MakeArcOfCircle(a2,gp_Pnt(7,10,-2),a1)
wire=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(a1,b1).Edge(),BRepBuilderAPI_MakeEdge(end.Value()).Edge(),BRepBuilderAPI_MakeEdge(b2,a2).Edge(),BRepBuilderAPI_MakeEdge(begin.Value()).Edge());assert wire.IsDone()
face=BRepBuilderAPI_MakeFace(wire.Wire());assert face.IsDone();tool=BRepPrimAPI_MakePrism(face.Face(),gp_Vec(0,0,3)).Shape();assert BRepCheck_Analyzer(tool).IsValid() and volume(tool)>0
stock=cut(stock,tool);final=volume(stock);expected=2*(120+9*math.pi);assert abs(initial-final-expected)<1e-6
tr=gp_Trsf();tr.SetTransformation(gp_Ax3(gp_Pnt(10,20,30),gp_Dir(0,0,1),gp_Dir(0,1,0)));p=gp_Pnt(7,24,35).Transformed(tr);assert abs(p.X()-4)<1e-9 and abs(p.Y()-3)<1e-9 and abs(p.Z()-5)<1e-9
plane=gp_Pln(gp_Pnt(0,0,0),gp_Dir(0,0,1));a=BRepBuilderAPI_MakeFace(plane,0,10,0,5).Face();b=BRepBuilderAPI_MakeFace(plane,10,20,0,5).Face();sew=BRepBuilderAPI_Sewing(.01,True,True,True,False);sew.Add(a);sew.Add(b);sew.Perform();shell=sew.SewedShape();assert count(shell,TopAbs_FACE)==2
args=TopTools_ListOfShape();args.Append(shell);tools=TopTools_ListOfShape();tools.Append(BRepBuilderAPI_MakeFace(gp_Pln(gp_Pnt(0,2,0),gp_Dir(0,1,0)),-100,100,-100,100).Face());split=BRepAlgoAPI_Splitter();split.SetArguments(args);split.SetTools(tools);split.SetNonDestructive(True);split.Build();assert split.IsDone();parts=split.Shape();assert count(parts,TopAbs_FACE)==4 and abs(area(parts)-area(shell))<1e-7
print(json.dumps({'stock_initial_mm3':initial,'stock_after_plunge_mm3':after_plunge,'stock_final_mm3':final,'removed_mm3':initial-final,'expected_removed_mm3':expected,'valid_single_solid':True,'rotated_frame_local_xyz':[p.X(),p.Y(),p.Z()],'shell_faces_before':2,'shell_faces_after':4,'shell_area_before_mm2':area(shell),'shell_area_after_mm2':area(parts)},indent=2))
