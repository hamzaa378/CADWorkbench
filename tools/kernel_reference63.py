import math,json
from OCP.gp import gp_Pnt,gp_Vec,gp_Ax2,gp_Dir
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakeCone,BRepPrimAPI_MakePrism
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Fuse
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace,BRepBuilderAPI_MakeVertex
from OCP.GC import GC_MakeArcOfCircle
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID,TopAbs_FACE,TopAbs_EDGE,TopAbs_IN
from OCP.TopoDS import TopoDS
from OCP.BRepAdaptor import BRepAdaptor_Surface
from OCP.GeomAbs import GeomAbs_Plane
from OCP.BRepClass import BRepClass_FaceClassifier
from OCP.BRepExtrema import BRepExtrema_DistShapeShape
results=[]
def volume(s):
    p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p.Mass()
def shapecheck(name,s,expected):
    it=TopExp_Explorer(s,TopAbs_SOLID);n=0
    while it.More():n+=1;it.Next()
    actual=volume(s);assert n==1 and BRepCheck_Analyzer(s).IsValid() and math.isclose(actual,expected,rel_tol=1e-7,abs_tol=1e-6),(name,n,actual,expected)
    results.append(dict(name=name,volume=actual,expected=expected,solids=n,result='PASS'))
def cut(a,b):
    op=BRepAlgoAPI_Cut(a,b);op.Build();assert op.IsDone();return op.Shape()
for mode in ('simple','counterbore','countersink'):
    base=BRepPrimAPI_MakeBox(60,40,12).Shape();direction=gp_Dir(0,0,-1);entry=gp_Ax2(gp_Pnt(10,10,12.01),direction);r=2;R=4;depth=5
    s=cut(base,BRepPrimAPI_MakeCylinder(entry,r,depth+.01).Shape());removed=math.pi*r*r*depth
    if mode=='counterbore':s=cut(s,BRepPrimAPI_MakeCylinder(entry,R,2.01).Shape());removed+=math.pi*(R*R-r*r)*2
    if mode=='countersink':s=cut(s,BRepPrimAPI_MakeCone(entry,R+.01,r,2.01).Shape());removed+=math.pi*2*(R*R+R*r-2*r*r)/3
    shapecheck(mode,s,28800-removed)
for angle in (30,60,90):
    t,R,L,W=1.5,2,15,40;a=math.radians(angle);outer=R+t
    def p(r,theta):return (r*math.sin(theta),-outer+r*math.cos(theta))
    def pt(q):return gp_Pnt(q[0],0,q[1])
    os,om,oe=p(outer,0),p(outer,a/2),p(outer,a);ins,im,ie=p(R,0),p(R,a/2),p(R,a)
    ot=(oe[0]+L*math.cos(a),oe[1]-L*math.sin(a));it=(ie[0]+L*math.cos(a),ie[1]-L*math.sin(a))
    wire=BRepBuilderAPI_MakeWire()
    def arc(x,y,z):wire.Add(BRepBuilderAPI_MakeEdge(GC_MakeArcOfCircle(pt(x),pt(y),pt(z)).Value()).Edge())
    def line(x,y):wire.Add(BRepBuilderAPI_MakeEdge(pt(x),pt(y)).Edge())
    arc(os,om,oe);line(oe,ot);line(ot,it);line(it,ie);arc(ie,im,ins);line(ins,os)
    f=BRepBuilderAPI_MakeFace(wire.Wire()).Face();fl=BRepPrimAPI_MakePrism(f,gp_Vec(0,W,0)).Shape();base=BRepPrimAPI_MakeBox(gp_Pnt(-60,0,-t),60,W,t).Shape();op=BRepAlgoAPI_Fuse(base,fl);op.Build();assert op.IsDone()
    shapecheck(f'edge flange {angle} deg',op.Shape(),60*W*t+W*(t*L+a*t*(R+t/2)))
# Test exact trimmed face classifier and boundary distance at an existing through cutout.
base=BRepPrimAPI_MakeCylinder(25,12).Shape();s=cut(base,BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0,0,0),gp_Dir(0,0,1)),5,12).Shape());it=TopExp_Explorer(s,TopAbs_FACE);top=None
while it.More():
    f=TopoDS.Face_s(it.Current());ad=BRepAdaptor_Surface(f,True)
    if ad.GetType()==GeomAbs_Plane and abs(ad.Plane().Location().Z()-12)<1e-8:top=f
    it.Next()
assert top is not None
for x,expected in [(0,False),(6,False),(12,True),(24,False)]:
    p=gp_Pnt(x,0,12);c=BRepClass_FaceClassifier(top,p,1e-7);v=BRepBuilderAPI_MakeVertex(p).Vertex();it=TopExp_Explorer(top,TopAbs_EDGE);dist=[]
    while it.More():
        d=BRepExtrema_DistShapeShape(v,it.Current());assert d.IsDone();dist.append(d.Value());it.Next()
    accepted=c.State()==TopAbs_IN and min(dist)>3+1e-6;assert accepted==expected,(x,accepted,expected)
    results.append(dict(name=f'annular face entry x={x}',accepted=accepted,minimum_boundary_distance=min(dist),result='PASS'))
print(json.dumps({'basis':'Independent Python OCP reference; not compiled application','cases':results},indent=2))
