#!/usr/bin/env python3
"""Independent kernel replay of C++ recipe; no native application or UI claims."""
import argparse, math, shutil, subprocess, tempfile
from pathlib import Path
from verify_s41_frame_kernel_reference import local
from verify_s35_kernel_reference import valid,vol,solids,audit
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.BRepAlgoAPI import BRepAlgoAPI_Fuse,BRepAlgoAPI_Cut
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax1,gp_Ax2,gp_Ax3,gp_Trsf,gp_Vec
from OCP.BRep import BRep_Builder
from OCP.TopoDS import TopoDS_Compound
from OCP.STEPControl import STEPControl_Writer,STEPControl_Reader,STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
ROOT=Path(__file__).resolve().parents[1]
def boolean(a,b,cut=False):
    op=(BRepAlgoAPI_Cut if cut else BRepAlgoAPI_Fuse)(a,b);op.Build();assert op.IsDone() and not op.Shape().IsNull();s=op.Shape();valid(s);return s
def tool(k,x,y,z,a,b,c):
    if k==0:return BRepPrimAPI_MakeBox(gp_Pnt(x,y,z),a,b,c).Shape()
    def cyl(X):return BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(X,y,z),gp_Dir(0,1,0)),a,b).Shape()
    if k==1:return cyl(x)
    assert k==2
    return boolean(boolean(BRepPrimAPI_MakeBox(gp_Pnt(x,y,z-a),c,b,2*a).Shape(),cyl(x)),cyl(x+c))
def run(exe,args,step):
    frames=[];bodies=[];oracles=[];motion=None
    for line in subprocess.check_output([str(exe),*args],text=True).splitlines():
        tag,*v=line.split()
        if tag=='FRAME':
            name,kind,*numbers=v;w,h,t,l,expected,*vectors=map(float,numbers);origin,x,y,z=[vectors[i:i+3] for i in range(0,12,3)]
            tr=gp_Trsf();tr.SetDisplacement(gp_Ax3(),gp_Ax3(gp_Pnt(*origin),gp_Dir(*z),gp_Dir(*x)))
            s=BRepBuilderAPI_Transform(local(kind,w,h,t,l),tr,True).Shape();valid(s);assert abs(vol(s)-expected)<max(1e-5,expected*1e-7);frames.append(s)
        elif tag=='BODY':bodies.append(None);oracles.append((v[0],float(v[1])))
        elif tag=='OP':
            k,cut=map(int,v[:2]);t=tool(k,*map(float,v[2:]));valid(t);before=0 if bodies[-1] is None else vol(bodies[-1]);s=t if bodies[-1] is None else boolean(bodies[-1],t,cut);assert vol(s)<before-1e-7 if cut else vol(s)>before+1e-7;bodies[-1]=s
        else:assert tag=='MOTION';motion=list(map(float,v))
    for b,(name,expected) in zip(bodies,oracles):valid(b);assert abs(vol(b)-expected)<max(1e-5,expected*1e-6),(name,vol(b),expected)
    x0,x1,z,travel,angle,seconds,length,mass,keys=motion
    for f in (0,.5,1):
        current=bodies.copy()
        for i,x in ((4,x0),(5,x1)):
            tr=gp_Trsf();tr.SetRotation(gp_Ax1(gp_Pnt(x,0,z),gp_Dir(0,1,0)),math.radians(angle*f));current[i]=BRepBuilderAPI_Transform(bodies[i],tr,True).Shape();valid(current[i]);assert abs(vol(current[i])-vol(bodies[i]))<1e-4
        tr=gp_Trsf();tr.SetTranslation(gp_Vec(travel*f,0,0));current[7]=BRepBuilderAPI_Transform(bodies[7],tr,True).Shape();valid(current[7]);print(f'PASS {args or ["default"]}: {len(frames)+len(bodies)} solids at {f:.1f} index, candidate pairs / max overlap={audit(frames+current)}',flush=True)
    print(f'Belt length={length:.6f} mm; added mass={mass:.6f} kg; index={travel:.3f} mm; duration={seconds:.6f} s; angle={angle:.6f} deg; keys={keys:.0f}',flush=True)
    if step:
        compound=TopoDS_Compound();builder=BRep_Builder();builder.MakeCompound(compound)
        for s in frames+bodies:builder.Add(compound,s)
        writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone;assert writer.Write(str(step))==IFSelect_RetDone
        reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone;assert reader.TransferRoots()>0;loaded=list(solids(reader.OneShape()));assert len(loaded)==len(frames)+len(bodies)
        for s in loaded:valid(s)
        assert abs(sum(map(vol,loaded))-sum(map(vol,frames+bodies)))<1e-2
        print(f'PASS STEP roundtrip: {len(loaded)} valid solids; aggregate volume conserved',flush=True)
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--step',type=Path);a=p.parse_args()
    with tempfile.TemporaryDirectory() as td:
        exe=Path(td)/'recipe';subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I'+str(ROOT/'src'),str(ROOT/'tests/conveyor_46_recipe_dump.cpp'),'-o',str(exe)],check=True)
        run(exe,[],a.step);run(exe,['alternate'],None)
