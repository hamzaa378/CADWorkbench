#!/usr/bin/env python3
"""Independent OCP replay of previously generated recipe STEP models.
Not native scene serialization, UI acceptance or continuous collision proof.
Supply the S46 22-solid conveyor and S38 25-solid default-home robot STEP files.
"""
import argparse, math, shutil, subprocess, tempfile
from pathlib import Path
from verify_s35_kernel_reference import valid,vol,solids,audit
from OCP.BRep import BRep_Builder
from OCP.TopoDS import TopoDS_Compound
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.gp import gp_Trsf,gp_Pnt,gp_Dir,gp_Ax1,gp_Vec
from OCP.STEPControl import STEPControl_Reader,STEPControl_Writer,STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
ROOT=Path(__file__).resolve().parents[1]
def load(path,count):
    r=STEPControl_Reader();assert r.ReadFile(str(path))==IFSelect_RetDone and r.TransferRoots()>0
    shapes=list(solids(r.OneShape()));assert len(shapes)==count
    for s in shapes:valid(s)
    return shapes
def transform(s,rotation=0,axis=(0,0,1),pivot=(0,0,0),delta=(0,0,0)):
    t=gp_Trsf();t.SetRotation(gp_Ax1(gp_Pnt(*pivot),gp_Dir(*axis)),math.radians(rotation))
    shift=gp_Trsf();shift.SetTranslation(gp_Vec(*delta));result=BRepBuilderAPI_Transform(s,shift.Multiplied(t),True).Shape();valid(result)
    assert abs(vol(result)-vol(s))<max(1e-4,vol(s)*1e-8)
    return result
def center(s):
    g=GProp_GProps();BRepGProp.VolumeProperties_s(s,g);p=g.CentreOfMass();return p.X(),p.Y(),p.Z()
def recipe(name,folder):
    exe=folder/name;subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I'+str(ROOT/'src'),str(ROOT/'tests'/f'{name}.cpp'),'-o',str(exe)],check=True)
    return subprocess.check_output([str(exe)],text=True).splitlines()
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--conveyor-step',type=Path,required=True);p.add_argument('--robot-step',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    assert not a.output.exists() and ROOT not in a.output.resolve().parents
    conveyor=load(a.conveyor_step,22);robot=load(a.robot_step,25)
    with tempfile.TemporaryDirectory() as d:
        lines=recipe('conveyor_46_recipe_dump',Path(d));meta=[]
        for line in lines:
            tag,*v=line.split()
            if tag=='FRAME':meta.append(float(v[6]))
            elif tag=='BODY':meta.append(float(v[1]))
            elif tag=='MOTION':motion=list(map(float,v))
        assert len(meta)==22
        for i,(s,expected) in enumerate(zip(conveyor,meta)):assert abs(vol(s)-expected)<max(.001,expected*1e-6),(i,vol(s),expected)
        lines=recipe('industrial_robot_38_recipe_dump',Path(d));defs=[];body=[];home=[];pose=-1
        for line in lines:
            tag,*v=line.split()
            if tag=='DEF':defs.append((float(v[1]),list(map(float,v[3:]))))
            elif tag=='BODY':body.append((int(v[0]),int(v[1]),int(v[5])))
            elif tag=='POSE':pose+=1
            elif tag=='FRAME' and pose==0:home.append(list(map(float,v)))
        assert len(body)==len(home)==25
        for i,(s,(definition,parent,joint),m) in enumerate(zip(robot,body,home)):
            expected,c=defs[definition];expected_center=[sum(m[j*3+k]*c[k] for k in range(3))+m[9+j] for j in range(3)]
            assert abs(vol(s)-expected)<max(.001,expected*1e-6) and math.dist(center(s),expected_center)<1e-4,(i,center(s),expected_center)
    x0,x1,z,travel,angle,seconds,*_=motion
    rotor=next(i for i,b in enumerate(body) if b[2]==0);moving={rotor}
    for i,(_,parent,_) in enumerate(body):
        if i!=0 and parent in moving:moving.add(i)
    poses=[]
    for fraction in (0,.5,1):
        c=conveyor.copy();r=robot.copy()
        for index,x in ((18,x0),(19,x1)):c[index]=transform(c[index],angle*fraction,(0,1,0),(x,0,z))
        c[21]=transform(c[21],delta=(travel*fraction,0,0))
        for i in moving:r[i]=transform(r[i],30*fraction,pivot=(0,0,12))
        r=[transform(s,90,delta=(4000,0,0)) for s in r]
        assert math.dist(center(c[21]),(center(conveyor[21])[0]+travel*fraction,*center(conveyor[21])[1:]))<1e-4
        checked=audit(c+r);poses.append(c+r);print(f'PASS cell sample {fraction}: 47 valid solids, candidate pairs/max overlap={checked}; conveyor {travel*fraction:.3f} mm, robot J1 {30*fraction:.3f} deg',flush=True)
    builder=BRep_Builder();compound=TopoDS_Compound();builder.MakeCompound(compound)
    for s in poses[-1]:builder.Add(compound,s)
    writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone and writer.Write(str(a.output))==IFSelect_RetDone
    result=load(a.output,47);assert abs(sum(map(vol,result))-sum(map(vol,poses[-1])))<.02
    print('PASS composed STEP roundtrip: 47 valid solids and conserved total volume. Example layout only, not a reachable pick-and-place cell.',flush=True)
if __name__=='__main__':main()
