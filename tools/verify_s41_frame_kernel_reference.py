#!/usr/bin/env python3
"""Independent replay of exported C++ member paths; not native Windows acceptance."""
import argparse, subprocess, tempfile, shutil
from pathlib import Path
from verify_s35_kernel_reference import vol,valid,solids,audit
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakePolygon,BRepBuilderAPI_MakeFace,BRepBuilderAPI_Transform
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
from OCP.gp import gp_Pnt,gp_Dir,gp_Vec,gp_Ax2,gp_Ax3,gp_Trsf
from OCP.BRep import BRep_Builder
from OCP.TopoDS import TopoDS_Compound
from OCP.BRepBndLib import BRepBndLib
from OCP.Bnd import Bnd_Box
from OCP.STEPControl import STEPControl_Writer,STEPControl_Reader,STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
ROOT=Path(__file__).resolve().parents[1]
def local(kind,w,h,t,l):
    inner=None
    if kind=='CHS':
        outer=BRepPrimAPI_MakeCylinder(w/2,l).Shape();inner=BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(0,0,-1),gp_Dir(0,0,1)),w/2-t,l+2).Shape()
    elif kind in ('L','I'):
        xy=[(0,0),(w,0),(w,t),(t,t),(t,h),(0,h)] if kind=='L' else [(0,0),(w,0),(w,t),((w+t)/2,t),((w+t)/2,h-t),(w,h-t),(w,h),(0,h),(0,h-t),((w-t)/2,h-t),((w-t)/2,t),(0,t)]
        polygon=BRepBuilderAPI_MakePolygon()
        for x,y in xy:polygon.Add(gp_Pnt(x-w/2,y-h/2,0))
        polygon.Close();assert polygon.IsDone();return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(polygon.Wire()).Face(),gp_Vec(0,0,l)).Shape()
    else:
        outer=BRepPrimAPI_MakeBox(gp_Pnt(-w/2,-h/2,0),w,h,l).Shape()
        if kind=='RHS':inner=BRepPrimAPI_MakeBox(gp_Pnt(-w/2+t,-h/2+t,-1),w-2*t,h-2*t,l+2).Shape()
    if inner is None:return outer
    cut=BRepAlgoAPI_Cut(outer,inner);cut.Build();assert cut.IsDone();return cut.Shape()
def run(exe,args,step):
    shapes=[]
    for line in subprocess.check_output([str(exe),*args],text=True).splitlines():
        name,kind,*numbers=line.split();w,h,t,l,v,*vectors=map(float,numbers);origin,x,y,z=[vectors[i:i+3] for i in range(0,12,3)]
        tr=gp_Trsf();tr.SetDisplacement(gp_Ax3(),gp_Ax3(gp_Pnt(*origin),gp_Dir(*z),gp_Dir(*x)))
        shape=BRepBuilderAPI_Transform(local(kind,w,h,t,l),tr,True).Shape();valid(shape);assert len(list(solids(shape)))==1;assert abs(vol(shape)-v)<max(1e-5,v*1e-7)
        inverse=BRepBuilderAPI_Transform(shape,tr.Inverted(),True).Shape();box=Bnd_Box();BRepBndLib.AddOptimal_s(inverse,box,False,False)
        for actual,expected in zip(box.Get(),[-w/2,-h/2,0,w/2,h/2,l]):assert abs(actual-expected)<1e-4,(name,actual,expected)
        shapes.append(shape)
    print(f'PASS {len(shapes)} valid solids, volumes and oriented bounds; candidate pairs / maximum overlap {audit(shapes)}',flush=True)
    if step:
        compound=TopoDS_Compound();builder=BRep_Builder();builder.MakeCompound(compound)
        for s in shapes:builder.Add(compound,s)
        writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone;assert writer.Write(str(step))==IFSelect_RetDone
        reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone;reader.TransferRoots();reimport=list(solids(reader.OneShape()));assert len(reimport)==len(shapes)
        for s in reimport:valid(s)
        assert abs(sum(map(vol,reimport))-sum(map(vol,shapes)))<1e-3
        print(f'PASS STEP round-trip: {len(shapes)} valid solids, aggregate volume conserved',flush=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--step',type=Path);a=parser.parse_args()
    with tempfile.TemporaryDirectory() as td:
        exe=Path(td)/'frames';subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I'+str(ROOT/'src/core'),str(ROOT/'tests/industrial_design_41_recipe_dump.cpp'),'-o',str(exe)],check=True)
        run(exe,[],a.step);run(exe,['mixed'],None)
