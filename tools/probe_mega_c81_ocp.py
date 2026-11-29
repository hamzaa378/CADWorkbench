"""Independent OCP primitive probe. Does not execute the native application."""
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax2,gp_Ax3,gp_Trsf,gp_Pln,gp_Vec
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform,BRepBuilderAPI_MakeFace,BRepBuilderAPI_Sewing,BRepBuilderAPI_MakeEdge
from OCP.BRepFilletAPI import BRepFilletAPI_MakeFillet
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Common,BRepAlgoAPI_Splitter
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.TopAbs import TopAbs_SOLID,TopAbs_FACE,TopAbs_EDGE
from OCP.TopExp import TopExp_Explorer
from OCP.TopoDS import TopoDS,TopoDS_Shell
from OCP.BRep import BRep_Tool,BRep_Builder
from OCP.BRepAdaptor import BRepAdaptor_Surface
from OCP.GeomAbs import GeomAbs_Cylinder
from OCP.BRepBndLib import BRepBndLib
from OCP.Bnd import Bnd_Box
from OCP.TopTools import TopTools_ListOfShape
import math,json

def items(s,t):
    exp=TopExp_Explorer(s,t);a=[]
    while exp.More():a.append(exp.Current());exp.Next()
    return a
def volume(s):
    p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p.Mass()
def area(s):
    p=GProp_GProps();BRepGProp.SurfaceProperties_s(s,p);return p.Mass()
def boolean(kind,a,b):
    op=kind(a,b);op.SetNonDestructive(True);op.Build();assert op.IsDone();s=op.Shape();assert BRepCheck_Analyzer(s).IsValid();return s
box=BRepPrimAPI_MakeBox(30,20,12).Shape();edge=TopoDS.Edge_s(items(box,TopAbs_EDGE)[0]);f=BRepFilletAPI_MakeFillet(box);f.Add(edge);i=f.Contour(edge);assert i>0 and f.NbEdges(i)==1
p=BRep_Tool.Pnt_s(f.FirstVertex(i));q=BRep_Tool.Pnt_s(f.LastVertex(i));assert abs(p.Distance(q)-12)<1e-9
f.SetRadius(.5,1.5,i,1);f.Build();assert f.IsDone();blend=f.Shape();assert BRepCheck_Analyzer(blend).IsValid() and len(items(blend,TopAbs_SOLID))==1 and 7100<volume(blend)<7200
# Use an actual through-bore, check full cylinder and an inset void along all of its axial extent.
plate=BRepPrimAPI_MakeBox(30,30,10).Shape();tool=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(10,12,-1),gp_Dir(0,0,1)),3,12).Shape();bored=boolean(BRepAlgoAPI_Cut,plate,tool)
rot=gp_Trsf();rot.SetRotation(__import__('OCP.gp',fromlist=['gp_Ax1']).gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,1,0)),math.pi/2)
horizontal=BRepBuilderAPI_Transform(bored,rot,True).Shape();to_stock=gp_Trsf();to_stock.SetTransformation(gp_Ax3(gp_Pnt(0,0,0),gp_Dir(1,0,0),gp_Dir(0,0,-1)));local=BRepBuilderAPI_Transform(horizontal,to_stock,True).Shape()
cylinders=[BRepAdaptor_Surface(TopoDS.Face_s(face)) for face in items(local,TopAbs_FACE) if BRepAdaptor_Surface(TopoDS.Face_s(face)).GetType()==GeomAbs_Cylinder];assert len(cylinders)==1
c=cylinders[0];axis=c.Cylinder().Axis().Direction();origin=c.Cylinder().Location();assert math.hypot(axis.X(),axis.Y())<1e-8 and abs(c.LastUParameter()-c.FirstUParameter()-2*math.pi)<1e-6
assert abs(origin.X()-10)<1e-7 and abs(origin.Y()-12)<1e-7 and abs(c.Cylinder().Radius()-3)<1e-7
probe=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(10,12,0),gp_Dir(0,0,1)),3-1e-5,10).Shape();void=boolean(BRepAlgoAPI_Common,local,probe);assert abs(volume(void))<1e-7
# Equal total volumes can still have missing and excess material.
target=BRepPrimAPI_MakeBox(10,10,10).Shape();stock=BRepPrimAPI_MakeBox(gp_Pnt(1,0,0),10,10,10).Shape();common=boolean(BRepAlgoAPI_Common,target,stock);missing=boolean(BRepAlgoAPI_Cut,target,stock);excess=boolean(BRepAlgoAPI_Cut,stock,target)
assert abs(volume(common)-900)<1e-7 and abs(volume(missing)-100)<1e-7 and abs(volume(excess)-100)<1e-7
# Same geometry as the native adjoining Y strips (not the older X strips).
sew=BRepBuilderAPI_Sewing(.01,True,True,True,False)
for y in (0,5):
    e=BRepBuilderAPI_MakeEdge(gp_Pnt(0,y,0),gp_Pnt(10,y,0)).Edge();sew.Add(BRepPrimAPI_MakePrism(e,gp_Vec(0,5,0)).Shape())
sew.Perform();shell=sew.SewedShape();assert len(items(shell,TopAbs_FACE))==2

def split(plane):
    args=TopTools_ListOfShape();args.Append(shell);tools=TopTools_ListOfShape();tools.Append(BRepBuilderAPI_MakeFace(plane,-100,100,-100,100).Face());op=BRepAlgoAPI_Splitter();op.SetArguments(args);op.SetTools(tools);op.SetNonDestructive(True);op.Build();assert op.IsDone();return [TopoDS.Face_s(x) for x in items(op.Shape(),TopAbs_FACE)]
plane=gp_Pln(gp_Pnt(4,0,0),gp_Dir(1,0,0));fragments=split(plane);assert len(fragments)==4;assert len(split(gp_Pln(gp_Pnt(0,2,0),gp_Dir(0,1,0))))==3
tr=gp_Trsf();tr.SetTransformation(plane.Position());sides={-1:[],1:[]}
for face in fragments:
    bounds=Bnd_Box();BRepBndLib.AddOptimal_s(BRepBuilderAPI_Transform(face,tr,True).Shape(),bounds,False,False);_,_,z,_,_,w=bounds.Get();side=1 if z>=-1e-6 and w>1e-6 else -1 if w<=1e-6 and z<-1e-6 else 0;assert side;sides[side].append(face)
areas=[]
for faces in sides.values():
    assert len(faces)==2 and any(a.IsSame(b) for a in items(faces[0],TopAbs_EDGE) for b in items(faces[1],TopAbs_EDGE));builder=BRep_Builder();region=TopoDS_Shell();builder.MakeShell(region)
    for face in faces:builder.Add(region,face)
    assert BRepCheck_Analyzer(region).IsValid();areas.append(area(region))
assert abs(sum(areas)-100)<1e-7
print(json.dumps({'variable_fillet_initial_mm3':volume(box),'variable_fillet_result_mm3':volume(blend),'variable_fillet_single_valid_solid':True,'rotated_recognized_bore_center_mm':[origin.X(),origin.Y()],'bore_diameter_mm':2*c.Cylinder().Radius(),'inner_witness_material_mm3':volume(void),'comparison_target_mm3':volume(target),'comparison_stock_mm3':volume(stock),'comparison_common_mm3':volume(common),'comparison_missing_mm3':volume(missing),'comparison_excess_mm3':volume(excess),'split_both_faces_count':len(fragments),'split_one_face_count':3,'trimmed_region_areas_mm2':areas},indent=2))
