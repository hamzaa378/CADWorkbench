"""Independent replay of actual C++ geometry recipes using Python OCP, not native CADWorkbench."""
import argparse, math, shutil, subprocess, tempfile
from pathlib import Path
import OCP
from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
from OCP.BRepBuilderAPI import BRepBuilderAPI_MakePolygon,BRepBuilderAPI_MakeFace,BRepBuilderAPI_Transform
from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut,BRepAlgoAPI_Fuse,BRepAlgoAPI_Common
from OCP.BRepCheck import BRepCheck_Analyzer
from OCP.BRepGProp import BRepGProp
from OCP.GProp import GProp_GProps
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID
from OCP.gp import gp_Pnt,gp_Dir,gp_Ax2,gp_Ax1,gp_Vec,gp_Trsf
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
ROOT=Path(__file__).resolve().parents[1]
def vol(s):
    p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p.Mass()
def solids(s):
    e=TopExp_Explorer(s,TopAbs_SOLID)
    while e.More():yield e.Current();e.Next()
def valid(s):
    assert not s.IsNull() and BRepCheck_Analyzer(s).IsValid() and len(list(solids(s)))==1 and vol(s)>0

def tool(k,x,y,z,a,b,c):
    p=gp_Pnt(x,y,z)
    if k==2:return BRepPrimAPI_MakeBox(p,a,b,c).Shape()
    if k in (0,1):return BRepPrimAPI_MakeCylinder(gp_Ax2(p,gp_Dir(0,0,1) if k==0 else gp_Dir(1,0,0)),a,b).Shape()
    poly=BRepBuilderAPI_MakePolygon()
    for i in range(6):poly.Add(gp_Pnt(x+a*math.cos(math.pi*i/3),y+a*math.sin(math.pi*i/3),z))
    poly.Close();return BRepPrimAPI_MakePrism(BRepBuilderAPI_MakeFace(poly.Wire()).Face(),gp_Vec(0,0,b)).Shape()
def rotate(s,axis,deg):
    tr=gp_Trsf();tr.SetRotation(gp_Ax1(gp_Pnt(0,0,0),gp_Dir(*axis)),math.radians(deg));return BRepBuilderAPI_Transform(s,tr,True).Shape()
def audit(shapes):
    boxes=[]
    for s in shapes:
        b=Bnd_Box();BRepBndLib.Add_s(s,b,False);boxes.append(b)
    count=0;maximum=0.
    for i,a in enumerate(shapes):
        for j in range(i+1,len(shapes)):
            if boxes[i].IsOut(boxes[j]):continue
            op=BRepAlgoAPI_Common(a,shapes[j]);op.Build();assert op.IsDone() and not op.Shape().IsNull(),(i,j)
            v=sum(abs(vol(s)) for s in solids(op.Shape()));assert v<=1e-4,(i,j,v)
            count+=1;maximum=max(maximum,v)
    return count,maximum

def run(exe,config,step=None):
    defs=[];oracles=[];shapes=[];ops=0
    for line in subprocess.check_output([str(exe),*map(str,config)],text=True).splitlines():
        tag,*v=line.split()
        if tag=='DEF':defs.append(None);oracles.append((v[0],float(v[1])))
        elif tag=='OP':
            k,cut=map(int,v[:2]);t=tool(k,*map(float,v[2:]));valid(t);s=defs[-1];before=vol(s) if s is not None else 0
            if s is None:assert not cut;s=t
            else:
                op=(BRepAlgoAPI_Cut if cut else BRepAlgoAPI_Fuse)(s,t);op.Build();assert op.IsDone();s=op.Shape()
            valid(s);after=vol(s);assert after<before-1e-7 if cut else after>before+1e-7;defs[-1]=s;ops+=1
        else:
            index=int(v[0]);x,y,z,roll=map(float,v[1:]);s=defs[index]
            if roll:s=rotate(s,(1,0,0),roll)
            tr=gp_Trsf();tr.SetTranslation(gp_Vec(x,y,z));s=BRepBuilderAPI_Transform(s,tr,True).Shape();valid(s);shapes.append(s)
    for s,(name,expected) in zip(defs,oracles):
        if expected:assert abs(vol(s)-expected)<=max(1e-5,expected*1e-6),(name,vol(s),expected)
    print(f'PASS {config}: {len(defs)} definitions, {ops} actual geometry operations, {len(shapes)} occurrences, candidate pairs/max overlap={audit(shapes)}',flush=True)
    if step is not None:
        from OCP.BRep import BRep_Builder
        from OCP.TopoDS import TopoDS_Compound
        from OCP.STEPControl import STEPControl_Writer, STEPControl_Reader, STEPControl_AsIs
        from OCP.IFSelect import IFSelect_RetDone
        builder=BRep_Builder();compound=TopoDS_Compound();builder.MakeCompound(compound)
        for s in shapes:builder.Add(compound,s)
        writer=STEPControl_Writer();assert writer.Transfer(compound,STEPControl_AsIs)==IFSelect_RetDone
        assert writer.Write(str(step))==IFSelect_RetDone
        reader=STEPControl_Reader();assert reader.ReadFile(str(step))==IFSelect_RetDone
        assert reader.TransferRoots()>0;loaded=reader.OneShape()
        assert len(list(solids(loaded)))==len(shapes) and BRepCheck_Analyzer(loaded).IsValid()
        print(f"PASS independent reference STEP roundtrip: {len(shapes)} solids",flush=True)
    if config[0]==30:
        for angle in (45,90,137):
            rotated=[rotate(s,(0,0,1),angle) if i in (4,5,6) else s for i,s in enumerate(shapes)]
            print(f'PASS rotor angle {angle}: candidate pairs/max overlap={audit(rotated)}',flush=True)

def main():
    parser=argparse.ArgumentParser();parser.add_argument('--step',type=Path,help='Optional independent default-pose STEP reference, outside the source tree');args=parser.parse_args()
    if args.step and (args.step.exists() or ROOT in args.step.resolve().parents):raise SystemExit('Use a new STEP output path outside the source tree.')
    print('OCP reference:',getattr(OCP,'__version__','unknown'),flush=True)
    with tempfile.TemporaryDirectory() as d:
        exe=Path(d)/'recipe';compiler=shutil.which('g++') or shutil.which('clang++');assert compiler
        subprocess.run([compiler,'-std=c++20','-O2','-I',str(ROOT/'src'),str(ROOT/'tests/industrial_shaft_35_recipe_dump.cpp'),'-o',str(exe)],check=True)
        for config in [(30,60,.10,.05,4),(20,45,.05,.02,8),(50,100,.30,.20,6)]:run(exe,config,args.step if config[0]==30 else None)
    print('PASS independent kernel replay; Windows native C++ and UI remain pending.')
if __name__=='__main__':main()
