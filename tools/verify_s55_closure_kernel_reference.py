#!/usr/bin/env python3
"""Independent OCP reference cases; not the compiled SceneDocument implementation."""
import argparse, math, json
from pathlib import Path
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace
from OCP.BRepOffsetAPI import BRepOffsetAPI_ThruSections,BRepOffsetAPI_MakePipe
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Fuse,BRepAlgoAPI_Common
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox
from OCP.gp import gp_Ax2,gp_Pnt,gp_Dir,gp_Circ
from verify_s54_profile_kernel_reference import check

def circle(x,y,z,r,normal=(0,0,1)):
    return BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(x,y,z),gp_Dir(*normal),gp_Dir(1,0,0)),r)).Edge()).Wire()

def loft(wires):
    builder=BRepOffsetAPI_ThruSections(True,False,1e-6)
    builder.CheckCompatibility(True)
    for w in wires:builder.AddWire(w)
    builder.Build();assert builder.IsDone()
    return builder.Shape()

def run():
    cases=[]
    for r1,r2,h1,h2,length in [(10,8,4,3,30),(10,10,2,2,20),(12,18,3,8,50)]:
        outer=loft([circle(0,0,0,r1),circle(0,0,length,r2)])
        inner=loft([circle(0,0,0,h1),circle(0,0,length,h2)])
        expected=math.pi*length/3*(r1*r1+r1*r2+r2*r2-h1*h1-h1*h2-h2*h2)
        cases.append(check(f'hollow circular loft {r1}/{r2} inner {h1}/{h2}',BRepAlgoAPI_Cut(outer,inner),expected))
    for R,r in [(20,2),(30,5),(50,3)]:
        path=circle(0,0,0,R)
        profile=BRepBuilderAPI_MakeFace(circle(R,0,0,r,(0,1,0))).Face()
        cases.append(check(f'closed circular sweep {R}/{r}',BRepOffsetAPI_MakePipe(path,profile),2*math.pi**2*R*r*r))
    a=BRepPrimAPI_MakeBox(20,10,5).Shape();b=BRepPrimAPI_MakeBox(gp_Pnt(0,0,0),20,10,2).Shape()
    cases.append(check('direct target cut reference',BRepAlgoAPI_Cut(a,b),600))
    c=BRepPrimAPI_MakeBox(gp_Pnt(0,0,5),20,10,2).Shape()
    cases.append(check('direct target join reference',BRepAlgoAPI_Fuse(a,c),1400))
    cases.append(check('direct target intersection reference',BRepAlgoAPI_Common(a,b),400))
    return {'scope':'Independent OCP geometry replay; not compiled application','cases':cases}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--report',type=Path,required=True);args=p.parse_args();report=run();args.report.write_text(json.dumps(report,indent=2)+'\n');print('PASS',len(report['cases']),'independent reference solids')
