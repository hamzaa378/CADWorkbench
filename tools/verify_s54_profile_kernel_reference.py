#!/usr/bin/env python3
"""Independent OCCT/Python replay; not a compiled CADWorkbench acceptance run."""
import argparse, json, math
from pathlib import Path
from OCP.BRepBuilderAPI import (BRepBuilderAPI_MakePolygon,BRepBuilderAPI_MakeFace,BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire)
from OCP.BRepPrimAPI import BRepPrimAPI_MakeRevol,BRepPrimAPI_MakePrism,BRepPrimAPI_MakeBox
from OCP.BRepOffsetAPI import BRepOffsetAPI_MakePipe
from OCP.BRepAlgoAPI import BRepAlgoAPI_Fuse,BRepAlgoAPI_Cut,BRepAlgoAPI_Common
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax1,gp_Ax2,gp_Circ,gp_Vec
from OCP.GC import GC_MakeArcOfCircle
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID

def face(points):
    p=BRepBuilderAPI_MakePolygon()
    for coords in points:p.Add(gp_Pnt(*coords))
    p.Close();return BRepBuilderAPI_MakeFace(p.Wire()).Face()

def check(name,builder,expected):
    assert builder.IsDone(),name
    s=builder.Shape();assert BRepCheck_Analyzer(s).IsValid(),name
    ex=TopExp_Explorer(s,TopAbs_SOLID);count=0
    while ex.More():count+=1;ex.Next()
    assert count==1,(name,count)
    p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);volume=p.Mass()
    assert math.isfinite(volume) and volume>0 and math.isclose(volume,expected,rel_tol=1e-6,abs_tol=1e-5),(name,volume,expected)
    return {"name":name,"volume_mm3":volume,"expected_mm3":expected,"solid_count":count}

def run():
    cases=[];axis=gp_Ax1(gp_Pnt(0,0,0),gp_Dir(0,1,0))
    section=face([(5,0,0),(15,0,0),(15,8,0),(5,8,0)])
    for degrees in (90,180,360):
        cases.append(check(f"rectangular profile revolve {degrees} degrees",BRepPrimAPI_MakeRevol(section,axis,math.radians(degrees),True),80*10*math.radians(degrees)))
    concave=face([(5,0,0),(15,0,0),(15,4,0),(9,4,0),(9,8,0),(5,8,0)])
    cases.append(check("concave profile revolution",BRepPrimAPI_MakeRevol(concave,axis,math.pi,True),(40*10+16*7)*math.pi))
    profile=face([(-2,-3,0),(2,-3,0),(2,3,0),(-2,3,0)])
    line=BRepBuilderAPI_MakeEdge(gp_Pnt(0,0,0),gp_Pnt(0,0,20)).Edge()
    wire=BRepBuilderAPI_MakeWire(line).Wire()
    cases.append(check("straight rectangular face sweep",BRepOffsetAPI_MakePipe(wire,profile),24*20))
    # A circular bend initially tangent to +Z in the XZ plane; profile remains normal.
    r=20;arc=GC_MakeArcOfCircle(gp_Pnt(0,0,0),gp_Pnt(r-r/math.sqrt(2),0,r/math.sqrt(2)),gp_Pnt(r,0,r)).Value()
    edge=BRepBuilderAPI_MakeEdge(arc).Edge();wire=BRepBuilderAPI_MakeWire(edge).Wire()
    cases.append(check("curved rectangular face sweep",BRepOffsetAPI_MakePipe(wire,profile),24*r*math.pi/2))
    second=BRepBuilderAPI_MakeEdge(gp_Pnt(r,0,r),gp_Pnt(r+15,0,r)).Edge();chain=BRepBuilderAPI_MakeWire(edge,second).Wire()
    cases.append(check("tangent arc-line chain sweep",BRepOffsetAPI_MakePipe(chain,profile),24*(r*math.pi/2+15)))
    # Annular face with a real inner loop.
    outer=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0,0,0),gp_Dir(0,0,1)),4)).Edge()).Wire()
    inner=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(gp_Circ(gp_Ax2(gp_Pnt(0,0,0),gp_Dir(0,0,1)),2)).Edge()).Wire();inner.Reverse()
    maker=BRepBuilderAPI_MakeFace(outer);maker.Add(inner);annulus=maker.Face()
    cases.append(check("annular face straight sweep",BRepOffsetAPI_MakePipe(BRepBuilderAPI_MakeWire(line).Wire(),annulus),math.pi*12*20))
    target=BRepPrimAPI_MakeBox(20,10,10).Shape();cutter=BRepPrimAPI_MakePrism(face([(10,0,0),(25,0,0),(25,10,0),(10,10,0)]),gp_Vec(0,0,10),True).Shape()
    for label,cls,expected in [("join copy",BRepAlgoAPI_Fuse,2500),("cut copy",BRepAlgoAPI_Cut,1000),("intersection copy",BRepAlgoAPI_Common,1000)]:
        cases.append(check(label,cls(target,cutter),expected))
    return {"scope":"Independent Python OCP reference, not compiled CADWorkbench", "cases":cases,"all_valid_positive_single_solids":True}
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--report',type=Path,required=True);args=parser.parse_args();r=run();args.report.write_text(json.dumps(r,indent=2)+'\n');print(f"PASS {len(r['cases'])} independent kernel reference solids")
