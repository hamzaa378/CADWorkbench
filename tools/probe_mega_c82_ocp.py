"""Independent primitive probe; does not run the Windows C++ application."""
import math,json,sys
from OCP.gp import gp_Pnt,gp_Dir,gp_Vec
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakePrism
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace,BRepBuilderAPI_Copy
from OCP.GC import GC_MakeArcOfCircle
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.TopAbs import TopAbs_SOLID
from OCP.TopExp import TopExp_Explorer

def volume(s):
    p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p.Mass()
def single(s):
    e=TopExp_Explorer(s,TopAbs_SOLID);n=0
    while e.More():n+=1;e.Next()
    return n==1 and BRepCheck_Analyzer(s).IsValid()
def slot(center,n,u,r,span,height):
    normal=gp_Vec(*n);direction=gp_Vec(*u);v=normal.Crossed(direction).Multiplied(r)
    base=gp_Pnt(*center);a=base.Translated(direction.Multiplied(-span/2));b=base.Translated(direction.Multiplied(span/2));a1=a.Translated(v);b1=b.Translated(v);b2=b.Translated(v.Reversed());a2=a.Translated(v.Reversed())
    end=GC_MakeArcOfCircle(b1,b.Translated(direction.Multiplied(r)),b2);begin=GC_MakeArcOfCircle(a2,a.Translated(direction.Multiplied(-r)),a1)
    assert end.IsDone() and begin.IsDone()
    w=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(a1,b1).Edge(),BRepBuilderAPI_MakeEdge(end.Value()).Edge(),BRepBuilderAPI_MakeEdge(b2,a2).Edge(),BRepBuilderAPI_MakeEdge(begin.Value()).Edge());assert w.IsDone()
    f=BRepBuilderAPI_MakeFace(w.Wire());assert f.IsDone();s=BRepPrimAPI_MakePrism(f.Face(),normal.Multiplied(height)).Shape();assert single(s);return s

def cut(a,b):
    c=BRepAlgoAPI_Cut(a,b);c.SetNonDestructive(True);c.Build();assert c.IsDone() and single(c.Shape());return c.Shape()
# Compare arbitrary slot orientation on orthogonal flange frames, as in a bent sheet.
expected=2*(9*math.pi+6*20);angles=[]
for deg in (0,35,90,145,-45):
    a=math.radians(deg);u=(math.cos(a),math.sin(a),0);v=(0,math.cos(a),math.sin(a))
    flat=BRepPrimAPI_MakeBox(60,60,2).Shape();folded=BRepPrimAPI_MakeBox(2,60,60).Shape()
    x=cut(flat,slot((30,30,-.001),(0,0,1),u,3,20,2.002));y=cut(folded,slot((-.001,30,30),(1,0,0),v,3,20,2.002))
    ra=volume(flat)-volume(x);rb=volume(folded)-volume(y);assert abs(ra-expected)<1e-6 and abs(rb-expected)<1e-6;angles.append({'angle_deg':deg,'flat_removed_mm3':ra,'folded_flange_removed_mm3':rb})
# Continue from already cut geometry, not from an ideal box replacement.
stock=BRepPrimAPI_MakeBox(gp_Pnt(0,0,-10),50,40,10).Shape();first=cut(stock,slot((20,10,-2),(0,0,1),(1,0,0),3,20,3));second=cut(BRepBuilderAPI_Copy(first).Shape(),slot((20,25,-2),(0,0,1),(1,0,0),3,20,3));repeated=cut(first,slot((20,10,-2),(0,0,1),(1,0,0),3,20,3));assert abs(volume(stock)-volume(first)-expected)<1e-6 and abs(volume(first)-volume(second)-expected)<1e-6 and abs(volume(first)-volume(repeated))<1e-6
result={'slot_checks':angles,'expected_slot_volume_mm3':expected,'stock_initial_mm3':volume(stock),'stock_after_first_mm3':volume(first),'stock_after_second_mm3':volume(second),'repeated_cut_removed_mm3':volume(first)-volume(repeated),'single_valid_solids':True}
if len(sys.argv)==2:
    import ezdxf
    d=ezdxf.readfile(sys.argv[1]);audit=d.audit();entities=list(d.modelspace());assert not audit.errors and not audit.fixes and sum(e.dxftype()=='ARC' for e in entities)==2 and sum(e.dxftype()=='CIRCLE' for e in entities)==1
    result['dxf']={'entities':len(entities),'arcs':2,'circles':1,'errors':len(audit.errors),'repairs':len(audit.fixes)}
print(json.dumps(result,indent=2))
