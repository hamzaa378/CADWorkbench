#!/usr/bin/env python3
"""Independent OCP replay of C++ stage recipes, not native CADWorkbench."""
import argparse, shutil, subprocess, tempfile
from pathlib import Path
from verify_s35_kernel_reference import tool, vol, valid, solids, audit, OCP
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut, BRepAlgoAPI_Fuse, BRepAlgoAPI_Common
from OCP.BRepBuilderAPI import BRepBuilderAPI_Transform
from OCP.gp import gp_Trsf, gp_Vec
from OCP.BRepCheck import BRepCheck_Analyzer
ROOT=Path(__file__).resolve().parents[1]
def translate(s,x,y,z):
    tr=gp_Trsf();tr.SetTranslation(gp_Vec(x,y,z));return BRepBuilderAPI_Transform(s,tr,True).Shape()
def run(exe,config,step=None):
    defs=[]; expected=[]; occurrences=[]; operations=0; travel=None
    for line in subprocess.check_output([str(exe),*map(str,config)],text=True).splitlines():
        tag,*v=line.split()
        if tag=='TRAVEL':travel=float(v[0])
        elif tag=='DEF':defs.append(None);expected.append((v[0],float(v[1])))
        elif tag=='OP':
            k,cut=map(int,v[:2]);t=tool(k,*map(float,v[2:]));valid(t);s=defs[-1];before=vol(s) if s is not None else 0
            if s is None:assert not cut;s=t
            else:
                op=(BRepAlgoAPI_Cut if cut else BRepAlgoAPI_Fuse)(s,t);op.Build();assert op.IsDone();s=op.Shape()
            valid(s);after=vol(s);assert after<before-1e-7 if cut else after>before+1e-7;defs[-1]=s;operations+=1
        elif tag=='BODY':
            index=int(v[0]);x,y,z=map(float,v[1:4]);moving=bool(int(v[4]));s=translate(defs[index],x,y,z);valid(s);occurrences.append((s,moving))
        else:raise AssertionError(tag)
    platen=len(config)==7 and bool(config[6]); count=35 if platen else 30
    assert travel and len(defs)==(14 if platen else 12) and len(occurrences)==count and sum(m for s,m in occurrences)==(9 if platen else 4)
    for s,(name,v) in zip(defs,expected):assert abs(vol(s)-v)<=max(1e-5,v*1e-6),(name,vol(s),v)
    print(f'PASS {config}: {len(defs)} definitions, {operations} kernel operations, {len(occurrences)} occurrences, all analytical volumes verified',flush=True)
    for offset in (-travel,-travel/2,0,travel/2,travel):
        shapes=[translate(s,offset,0,0) if moving and offset else s for s,moving in occurrences]
        print(f'  offset {offset:.3f} mm: pairs/max overlap={audit(shapes)}',flush=True)
    if tuple(config)==(360,100,20,100,16,.10,1):
        # A 10 mm cube intersects the tooling platen in the centre of travel,
        # but both end poses are clear. Independent BRep witness, not a native UI test.
        obstacle=tool(2,175,0,65,10,10,10)
        volumes=[]
        for offset in (-travel,0,travel):
            overlap=0.
            for shape,moving in occurrences:
                s=translate(shape,offset,0,0) if moving and offset else shape
                common=BRepAlgoAPI_Common(s,obstacle);common.Build();assert common.IsDone() and not common.Shape().IsNull()
                overlap+=sum(abs(vol(solid)) for solid in solids(common.Shape()))
            volumes.append(overlap)
        assert volumes[0]<=1e-4 and volumes[1]>1 and volumes[2]<=1e-4,volumes
        print('PASS independent midpoint obstruction witness: shared volume at start/mid/end =',volumes,'mm^3',flush=True)
    if step:
        from OCP.BRep import BRep_Builder
        from OCP.TopoDS import TopoDS_Compound
        from OCP.STEPControl import STEPControl_Writer, STEPControl_Reader, STEPControl_AsIs
        from OCP.IFSelect import IFSelect_RetDone
        builder=BRep_Builder(); compound=TopoDS_Compound();builder.MakeCompound(compound)
        for s,_ in occurrences:builder.Add(compound,s)
        writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone;assert writer.Write(str(step))==IFSelect_RetDone
        reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone;assert reader.TransferRoots()>0;loaded=reader.OneShape();assert len(list(solids(loaded)))==count and BRepCheck_Analyzer(loaded).IsValid()
        print(f'PASS STEP reimport: {count} valid solids',flush=True)
def main():
    parser=argparse.ArgumentParser();parser.add_argument('--step',type=Path);parser.add_argument('--platen-step',type=Path);args=parser.parse_args()
    for path in (args.step,args.platen_step):
        if path and (path.exists() or ROOT in path.resolve().parents):raise SystemExit('Use a new STEP output path outside the source tree.')
    print('OCP reference:',OCP.__version__,flush=True)
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/'stage';compiler=shutil.which('g++') or shutil.which('clang++');assert compiler
        subprocess.run([compiler,'-std=c++20','-O2','-I',str(ROOT/'src'),str(ROOT/'tests/industrial_linear_stage_36_recipe_dump.cpp'),'-o',str(exe)],check=True)
        for i,config in enumerate([(360,100,20,100,16,.10),(240,80,16,160,12,.25),(600,160,28,60,16,.05),(360,100,20,100,16,.10,1),(240,80,16,160,12,.25,1),(600,160,28,60,16,.05,1),(420,100,24,120,16,.10,1)]):run(exe,config,args.step if i==0 else args.platen_step if i==3 else None)
    print('PASS independent sampled kernel replay; native Windows application and continuous collision checks pending.',flush=True)
if __name__=='__main__':main()
