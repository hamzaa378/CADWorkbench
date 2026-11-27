#!/usr/bin/env python3
"""Independent OCP replay of the C++ bridge recipes; not a native build."""
import argparse, subprocess, tempfile, shutil
from pathlib import Path
from verify_s35_kernel_reference import tool,vol,valid,solids,audit
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.gp import gp_Trsf,gp_Vec
from OCP.BRep import BRep_Builder
from OCP.TopoDS import TopoDS_Compound
from OCP.STEPControl import STEPControl_Writer,STEPControl_Reader,STEPControl_AsIs
from OCP.IFSelect import IFSelect_RetDone
ROOT=Path(__file__).resolve().parents[1]
def run(exe, config, step):
    defs=[]; oracle=[]; bodies=[]; poses=[]; ops=0
    for line in subprocess.check_output([str(exe),*map(str,config)],text=True).splitlines():
        tag,*v=line.split()
        if tag=='DEF':defs.append(None);oracle.append(float(v[1]))
        elif tag=='OP':
            k,cut=map(int,v[:2]);s=tool(k,*map(float,v[2:]));valid(s)
            if cut:
                old=vol(defs[-1]);op=BRepAlgoAPI_Cut(defs[-1],s);op.Build();assert op.IsDone();s=op.Shape();assert vol(s)<old
            else:assert defs[-1] is None
            valid(s);defs[-1]=s;ops+=1
        elif tag=='BODY':bodies.append(int(v[0]))
        elif tag=='POSE':poses.append([])
        elif tag=='AT':poses[-1].append(list(map(float,v)))
        else:raise AssertionError(tag)
    assert len(defs)==9 and len(bodies)==14 and len(poses)==9
    for s,v in zip(defs,oracle):assert abs(vol(s)-v)<max(1e-5,v*1e-7)
    print(f'PASS {config}: {len(defs)} definitions, {ops} recipe operations',flush=True)
    for i,pose in enumerate(poses):
        assert len(pose)==14;shapes=[]
        for j,at in zip(bodies,pose):
            tr=gp_Trsf();tr.SetTranslation(gp_Vec(*at));s=BRepBuilderAPI_Transform(defs[j],tr,True).Shape();valid(s);shapes.append(s)
        print(f'  pose {i}: candidate pairs / maximum overlap {audit(shapes)}',flush=True)
        if i==0 and step:
            compound=TopoDS_Compound();builder=BRep_Builder();builder.MakeCompound(compound)
            for s in shapes:builder.Add(compound,s)
            writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone;assert writer.Write(str(step))==IFSelect_RetDone
            reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone;reader.TransferRoots();reimport=list(solids(reader.OneShape()));assert len(reimport)==14
            for s in reimport:valid(s)
            assert abs(sum(map(vol,reimport))-sum(map(vol,shapes)))<1e-3
            print('  STEP round-trip: 14 valid solids, aggregate volume conserved',flush=True)
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--step',type=Path);a=parser.parse_args()
    with tempfile.TemporaryDirectory() as td:
        exe=Path(td)/'bridge';subprocess.run([shutil.which('g++') or shutil.which('clang++'),'-std=c++20','-O2','-I'+str(ROOT/'src/core'),str(ROOT/'tests/bridge_gantry_40_recipe_dump.cpp'),'-o',str(exe)],check=True)
        for i,c in enumerate([(1200,800,400,320,60,4),(600,400,200,200,40,2),(3000,2000,1000,1000,100,8)]):run(exe,c,a.step if i==0 else None)
