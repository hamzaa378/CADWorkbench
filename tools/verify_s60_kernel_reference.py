#!/usr/bin/env python3
"""Independent OCP geometry replay, not compiled C++ application acceptance."""
import argparse,json,math
from pathlib import Path
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire
from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax2,gp_Circ,gp_Vec
from verify_s54_profile_kernel_reference import check,face

def cut(a,b):
    op=BRepAlgoAPI_Cut(a,b);assert op.IsDone();return op

def loft(x,r0,r1):
    b=BRepOffsetAPI_ThruSections(True,False,1e-6)
    for z,r in [(0,r0),(20,r1)]:b.AddWire(BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(x,0,z),gp_Dir(0,0,1)),r)).Edge()).Wire())
    b.Build();assert b.IsDone();return b.Shape()

def run():
    results=[]
    for r0,r1 in [(2,2),(2,3),(3,2)]:
        outer=loft(0,15,15);a=loft(-5,r0,r1);b=loft(5,r0,r1);first=cut(outer,a);second=cut(first.Shape(),b)
        results.append(check(f'two-bore loft {r0} to {r1}',second,math.pi*225*20-2*math.pi*20*(r0*r0+r0*r1+r1*r1)/3))
    for depth in (5,8):
        outer=BRepPrimAPI_MakeBox(40,30,10).Shape();a=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(10,10,10),gp_Dir(0,0,-1)),2,depth).Shape();b=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(25,20,10),gp_Dir(0,0,-1)),2,depth).Shape();op=cut(cut(outer,a).Shape(),b)
        results.append(check(f'two blind holes {depth}',op,12000-8*math.pi*depth))
    outer=BRepPrimAPI_MakeBox(40,30,10).Shape();a=BRepPrimAPI_MakeBox(gp_Pnt(5,5,0),5,5,10).Shape();b=BRepPrimAPI_MakeBox(gp_Pnt(20,10,0),10,10,10).Shape();results.append(check('two rectangular sketch cutouts',cut(cut(outer,a).Shape(),b),10750))
    return {'scope':'Independent OCP reference only; native application not executed','cases':results}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--output',type=Path,required=True);a=p.parse_args();result=run();a.output.write_text(json.dumps(result,indent=2)+'\n');print(f"PASS: {len(result['cases'])} reference solids")
