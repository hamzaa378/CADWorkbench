#!/usr/bin/env python3
"""Replay actual solid recipes and portable rigid transforms using independent OCP."""
import argparse,math,shutil,subprocess,tempfile
from pathlib import Path
from verify_s35_kernel_reference import tool,vol,valid,solids,audit,rotate,OCP
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Fuse
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.gp import gp_Trsf
ROOT=Path(__file__).resolve().parents[1]
def run(exe,config,step=None):
    defs=[];meta=[];bodies=[];poses=[];ops=0
    for line in subprocess.check_output([str(exe),*map(str,config)],text=True).splitlines():
        tag,*v=line.split()
        if tag=='DEF':defs.append(None);meta.append(v)
        elif tag=='OP':
            k,cut=map(int,v[:2]);t=tool(k,*map(float,v[2:]));valid(t);s=defs[-1];before=vol(s) if s is not None else 0
            if s is None:assert not cut;s=t
            else:
                op=(BRepAlgoAPI_Cut if cut else BRepAlgoAPI_Fuse)(s,t);op.Build();assert op.IsDone();s=op.Shape()
            valid(s);after=vol(s);assert after<before-1e-7 if cut else after>before+1e-7;defs[-1]=s;ops+=1
        elif tag=='BODY':bodies.append(int(v[0]))
        elif tag=='POSE':poses.append([])
        elif tag=='FRAME':poses[-1].append(list(map(float,v)))
        else:raise AssertionError(tag)
    assert len(defs)==16 and len(bodies)==25 and len(poses)==13
    for i,(name,volume,orient,*centroid) in enumerate(meta):
        s=defs[i];a=int(orient);s=rotate(s,(1,0,0),-90) if a==1 else rotate(s,(0,1,0),90) if a==2 else s;defs[i]=s
        assert abs(vol(s)-float(volume))<=max(1e-5,float(volume)*1e-6),(name,vol(s),volume)
        p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);c=p.CentreOfMass();assert math.dist((c.X(),c.Y(),c.Z()),list(map(float,centroid)))<1e-6,(name,c.X(),c.Y(),c.Z(),centroid)
    print(f'PASS {config}: 16 definitions, {ops} operations, exact volume and centroid oracles',flush=True)
    for j,frames in enumerate(poses):
        shapes=[];assert len(frames)==25
        for i,m in enumerate(frames):
            t=gp_Trsf();t.SetValues(m[0],m[1],m[2],m[9],m[3],m[4],m[5],m[10],m[6],m[7],m[8],m[11]);s=BRepBuilderAPI_Transform(defs[bodies[i]],t,True).Shape();valid(s);shapes.append(s)
        print(f'  {"reference pose" if j<4 else "IK path sample"} {j if j<4 else j-4}: 25 solids; pairs/max overlap={audit(shapes)}',flush=True)
        if j==0 and step:
            from OCP.BRep import BRep_Builder
            from OCP.TopoDS import TopoDS_Compound
            from OCP.STEPControl import STEPControl_Writer,STEPControl_Reader,STEPControl_AsIs
            from OCP.IFSelect import IFSelect_RetDone
            from OCP.BRepCheck import BRepCheck_Analyzer
            b=BRep_Builder();c=TopoDS_Compound();b.MakeCompound(c)
            for s in shapes:b.Add(c,s)
            w=STEPControl_Writer();assert w.Transfer(c,STEPControl_AsIs)==IFSelect_RetDone;assert w.Write(str(step))==IFSelect_RetDone
            r=STEPControl_Reader();assert r.ReadFile(str(step))==IFSelect_RetDone;assert r.TransferRoots()>0;s=r.OneShape();assert len(list(solids(s)))==25 and BRepCheck_Analyzer(s).IsValid();print('PASS STEP roundtrip: 25 valid solids',flush=True)
def main():
    p=argparse.ArgumentParser();p.add_argument('--step',type=Path);a=p.parse_args();assert not a.step or (not a.step.exists() and ROOT not in a.step.resolve().parents)
    print('OCP',OCP.__version__,flush=True)
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/'robot';subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I',str(ROOT/'src'),str(ROOT/'tests/industrial_robot_38_recipe_dump.cpp'),'-o',str(exe)],check=True)
        run(exe,(200,180,.1),a.step);run(exe,(120,120,.25));run(exe,(450,450,.05))
if __name__=='__main__':main()
