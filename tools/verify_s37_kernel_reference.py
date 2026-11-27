#!/usr/bin/env python3
"""Independent OpenCascade recipe replay; not the native CADWorkbench app."""
import argparse, itertools, math, shutil, subprocess, tempfile
from pathlib import Path
from verify_s35_kernel_reference import tool, vol, valid, solids, audit, OCP
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut, BRepAlgoAPI_Fuse
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.gp import gp_Trsf,gp_Vec,gp_Ax1,gp_Pnt,gp_Dir
from OCP.BRepCheck import BRepCheck_Analyzer
ROOT=Path(__file__).resolve().parents[1]
def move(s,x,y,z):
    t=gp_Trsf();t.SetTranslation(gp_Vec(x,y,z));return BRepBuilderAPI_Transform(s,t,True).Shape()
def rotate(s,a):
    if not a:return s
    t=gp_Trsf();t.SetRotation(gp_Ax1(gp_Pnt(),gp_Dir(0,0,1) if a==1 else gp_Dir(0,1,0)),math.pi/2 if a==1 else -math.pi/2);return BRepBuilderAPI_Transform(s,t,True).Shape()
def run(exe,config,step=None):
    defs=[];volumes=[];bodies=[];travel=None;ops=0
    for line in subprocess.check_output([str(exe),*map(str,config)],text=True).splitlines():
        tag,*v=line.split()
        if tag=='TRAVEL':travel=tuple(map(float,v))
        elif tag=='DEF':defs.append(None);volumes.append((v[0],float(v[1])))
        elif tag=='OP':
            k,cut=map(int,v[:2]);t=tool(k,*map(float,v[2:]));valid(t);s=defs[-1];before=vol(s) if s is not None else 0
            if s is None:assert not cut;s=t
            else:
                op=(BRepAlgoAPI_Cut if cut else BRepAlgoAPI_Fuse)(s,t);op.Build();assert op.IsDone();s=op.Shape()
            valid(s);after=vol(s);assert after<before-1e-7 if cut else after>before+1e-7;defs[-1]=s;ops+=1
        elif tag=='BODY':
            idx=int(v[0]);x,y,z=map(float,v[1:4]);a,parent,slide=map(int,v[4:]);i=len(bodies);assert not i or parent<i
            moving=set(bodies[parent][1]) if i else set()
            if slide:moving.add(a)
            s=move(rotate(defs[idx],a),x,y,z);valid(s);bodies.append((s,moving))
        else:raise AssertionError(tag)
    assert len(defs)==24 and len(bodies)==33 and travel
    for shape,(name,expected) in zip(defs,volumes):assert abs(vol(shape)-expected)<=max(1e-5,expected*1e-6),(name,vol(shape),expected)
    print(f'PASS {config}: 24 definitions, {ops} operations, 33 solids, analytical volumes',flush=True)
    for q in [(0,0,0),*itertools.product(*[(-v,v) for v in travel])]:
        shapes=[move(s,*[q[a] if a in m else 0 for a in range(3)]) if m else s for s,m in bodies]
        print(f'  {q}: pairs/max overlap={audit(shapes)}',flush=True)
    if step:
        from OCP.BRep import BRep_Builder
        from OCP.TopoDS import TopoDS_Compound
        from OCP.STEPControl import STEPControl_Writer,STEPControl_Reader,STEPControl_AsIs
        from OCP.IFSelect import IFSelect_RetDone
        builder=BRep_Builder();compound=TopoDS_Compound();builder.MakeCompound(compound)
        for s,_ in bodies:builder.Add(compound,s)
        writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone;assert writer.Write(str(step))==IFSelect_RetDone
        reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone;assert reader.TransferRoots()>0;s=reader.OneShape();assert len(list(solids(s)))==33 and BRepCheck_Analyzer(s).IsValid();print('PASS STEP reimport: 33 valid solids',flush=True)
def main():
    p=argparse.ArgumentParser();p.add_argument('--step',type=Path);p.add_argument('--all',action='store_true');a=p.parse_args()
    if a.step and (a.step.exists() or ROOT in a.step.resolve().parents):raise SystemExit('Use a new STEP path outside source tree')
    print('OCP',OCP.__version__,flush=True)
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/'machine';compiler=shutil.which('g++') or shutil.which('clang++');assert compiler
        subprocess.run([compiler,'-std=c++20','-O2','-I',str(ROOT/'src'),str(ROOT/'tests/cartesian_machine_37_recipe_dump.cpp'),'-o',str(exe)],check=True)
        run(exe,(360,300,240,64,.10),a.step)
        if a.all:
            for config in [(200,180,160,50,.25),(650,600,500,100,.05)]:run(exe,config)
    print('PASS independent nominal Cartesian geometry; native app and continuous path validation pending',flush=True)
if __name__=='__main__':main()
