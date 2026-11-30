#!/usr/bin/env python3
"""Persistent, unissued 3-axis manufacturing job replay using OCP.
Independent of the native CADWorkbench GUI. Fixed aligned rectangular initial stock,
vertical flat-end tool and nominal linear path only. No CNC or safety approval.
"""
import argparse
import csv
import hashlib
import io
import json
import math
from pathlib import Path
import re
import tempfile
import shutil

from cadscene_inspect import unique_object

SCHEMA = 'cadworkbench.manufacturing-job.v1'
COLUMNS = ['move','x_mm','y_mm','z_mm','rate_mm_min','status']
MAX_OPERATIONS = 16
MAX_MOVES = 512
MAX_SWEEPS = 256
MAX_JOB_SWEEPS = 512
SCOPE = 'UNISSUED ideal 3-axis flat-end stock replay; conservative fixture boxes only; no CNC, holder/machine certification, cutting forces or formal approval.'


def need(condition, message):
    if not condition:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def bounded_read(path, limit):
    with path.open('rb') as f:
        data = f.read(limit+1)
    need(len(data)<=limit, f'Input too large: {path.name}')
    return data


def strict_json(data):
    return json.loads(data, object_pairs_hook=unique_object, parse_constant=lambda v: (_ for _ in ()).throw(ValueError('Nonfinite JSON: '+v)))


def keys(obj, expected):
    need(isinstance(obj,dict) and set(obj)==set(expected.split()),'Unexpected or missing job fields: '+expected)


def num(v,lo,hi):
    need(type(v) in (int,float) and lo<=v<=hi,'Numeric value outside supported bounds')
    return float(v)


def vec(v):
    need(isinstance(v,list) and len(v)==3,'Expected three coordinates')
    return tuple(num(x,-1e6,1e6) for x in v)


def parse_moves(data,safe,depth):
    reader=csv.reader(io.StringIO(data.decode('utf-8-sig'),newline=''),strict=True)
    need(next(reader,None)==COLUMNS,'Unexpected nominal CSV header')
    a=(0.,0.,safe); moves=[]; sweeps=[]; distance=seconds=0.; cutting=False
    for row in reader:
        need(len(moves)<MAX_MOVES and len(row)==6 and row[-1]=='UNISSUED_NOMINAL','Invalid nominal CSV row/status or move budget')
        try: x,y,z,rate=map(float,row[1:5])
        except ValueError as exc: raise ValueError('Invalid CSV numeric field') from exc
        for v in (x,y): num(v,-10000,10000)
        num(z,-depth,safe);num(rate,1,100000)
        b=(x,y,z); same=a[:2]==b[:2]; kind=row[0]
        if kind=='RAPID_XY': need(a[2]==z==safe,'Rapid below safe plane')
        elif kind=='FEED_Z':
            need(same and z<a[2] and z<0,'Invalid vertical plunge');sweeps.append((b,b));cutting=True
        elif kind=='RETRACT_Z': need(same and z==safe and a[2]<safe,'Invalid retract')
        elif kind=='FEED_XY':
            need(z==a[2] and z<0,'Traverse must remain at cutting depth')
            length=math.dist(a,b)
            if length: need(length>1e-7,'Traverse below modelling tolerance');sweeps.append((a,b))
        else: raise ValueError('Unsupported nominal move: '+kind)
        d=math.dist(a,b);distance+=d;seconds+=60*d/rate
        moves.append((a,b));a=b
        need(len(sweeps)<=MAX_SWEEPS,'Cutting sweep budget exceeded')
    need(cutting and a[2]==safe,'Path must cut and finish at clearance')
    return moves,sweeps,distance,seconds


def segment_box(a,b,lo,hi):
    """Closed segment vs closed AABB. Touching is potential contact."""
    t0,t1=0.,1.
    for i in range(3):
        d=b[i]-a[i]
        if not d:
            if not lo[i]<=a[i]<=hi[i]:return False
            continue
        u,v=sorted(((lo[i]-a[i])/d,(hi[i]-a[i])/d))
        t0=max(t0,u);t1=min(t1,v)
        if t0>t1:return False
    return True


def fixture_check(moves,fixtures,radius,height,margin):
    for j,(lo,hi) in enumerate(fixtures,1):
        low=[lo[0]-radius-margin,lo[1]-radius-margin,lo[2]-height-margin]
        high=[hi[0]+radius+margin,hi[1]+radius+margin,hi[2]+margin]
        for k in range(3):
            pad=1e-7+1e-12*max(abs(low[k]),abs(high[k]));low[k]-=pad;high[k]+=pad
        for i,(a,b) in enumerate(moves,1):
            need(not segment_box(a,b,low,high),f'Potential fixture contact: fixture {j}, move {i}')


def prepare(path):
    path=Path(path).resolve(); spec_bytes=bounded_read(path,256*1024);spec=strict_json(spec_bytes)
    keys(spec,'schema units stock fixtures operations');need(spec['schema']==SCHEMA and spec['units']=='mm','Unsupported job schema or units')
    keys(spec['stock'],'width length thickness');dims=tuple(num(spec['stock'][k],.001,1000) for k in ('width','length','thickness'))
    need(isinstance(spec['fixtures'],list) and len(spec['fixtures'])<=64,'Invalid fixture inventory')
    fixtures=[]
    for f in spec['fixtures']:
        keys(f,'lo hi');lo,hi=vec(f['lo']),vec(f['hi']);need(all(x<y for x,y in zip(lo,hi)),'Invalid fixture extent');fixtures.append((lo,hi))
    ops=spec['operations'];need(isinstance(ops,list) and 1<=len(ops)<=MAX_OPERATIONS,'Invalid operation count')
    prepared=[];ids=set();total=0
    for op in ops:
        keys(op,'id csv sha256 safe_z max_depth radius flute_length envelope_height margin')
        opid=op['id'];need(isinstance(opid,str) and re.fullmatch(r'[A-Za-z0-9_-]{1,48}',opid) and opid.casefold() not in ids,'Invalid or duplicate operation ID');ids.add(opid.casefold())
        name=op['csv'];need(isinstance(name,str) and re.fullmatch(r'[A-Za-z0-9_-]{1,80}\.csv',name),'Use a simple relative CSV filename')
        inp=path.parent/name;need(inp.is_file() and not inp.is_symlink(),'CSV must be a local regular file')
        data=bounded_read(inp,1024*1024);need(digest(data)==op['sha256'],'Toolpath SHA256 mismatch: '+opid)
        safe=num(op['safe_z'],1,1000);depth=num(op['max_depth'],.001,1000);radius=num(op['radius'],.001,1000);flute=num(op['flute_length'],.001,1000);height=num(op['envelope_height'],.001,1000);margin=num(op['margin'],0,1000)
        need(depth<dims[2]-1e-4 and flute>=depth and height>=flute and radius<=min(dims[:2])/2,'Invalid cutter/stock envelope; retained base required')
        moves,sweeps,distance,seconds=parse_moves(data,safe,depth)
        fixture_check(moves,fixtures,radius,height,margin)
        total+=len(sweeps);need(total<=MAX_JOB_SWEEPS,'Whole-job sweep budget exceeded')
        prepared.append((op,data,sweeps,distance,seconds))
    return spec_bytes,spec,dims,prepared


def replay(job,destination):
    # Entire job is validated (including future operation fixture contacts) before
    # any kernel work. Snapshot the checked bytes, not a second read of the inputs.
    spec_bytes,spec,dims,ops=prepare(job)
    destination=Path(destination).absolute();need(not destination.exists() and not destination.is_symlink() and destination.parent.is_dir(),'Choose a new output directory under an existing parent')
    from OCP.gp import gp_Pnt,gp_Dir,gp_Ax2,gp_Vec
    from OCP.BRepPrimAPI import BRepPrimAPI_MakeBox,BRepPrimAPI_MakeCylinder,BRepPrimAPI_MakePrism
    from OCP.BRepBuilderAPI import BRepBuilderAPI_MakeEdge,BRepBuilderAPI_MakeWire,BRepBuilderAPI_MakeFace
    from OCP.GC import GC_MakeArcOfCircle
    from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
    from OCP.BRepGProp import BRepGProp
    from OCP.GProp import GProp_GProps
    from OCP.BRepCheck import BRepCheck_Analyzer
    from OCP.TopAbs import TopAbs_SOLID
    from OCP.TopExp import TopExp_Explorer
    from OCP.BRepTools import BRepTools
    def volume(s):
        p=GProp_GProps();BRepGProp.VolumeProperties_s(s,p);return p.Mass()
    def solid(s):
        need(not s.IsNull() and BRepCheck_Analyzer(s).IsValid(),'Invalid kernel geometry')
        ex=TopExp_Explorer(s,TopAbs_SOLID);n=0
        while ex.More(): n+=1;ex.Next()
        need(n==1,'Operation must retain exactly one solid')
        return s
    def cutter(a,b,r):
        z=b[2];h=1-z
        if a==b:return solid(BRepPrimAPI_MakeCylinder(gp_Ax2(gp_Pnt(*b),gp_Dir(0,0,1)),r,h).Shape())
        dx,dy=b[0]-a[0],b[1]-a[1];l=math.hypot(dx,dy);ux,uy=dx/l,dy/l;nx,ny=-uy*r,ux*r
        a1,b1,b2,a2=(gp_Pnt(a[0]+nx,a[1]+ny,z),gp_Pnt(b[0]+nx,b[1]+ny,z),gp_Pnt(b[0]-nx,b[1]-ny,z),gp_Pnt(a[0]-nx,a[1]-ny,z))
        end=GC_MakeArcOfCircle(b1,gp_Pnt(b[0]+ux*r,b[1]+uy*r,z),b2);begin=GC_MakeArcOfCircle(a2,gp_Pnt(a[0]-ux*r,a[1]-uy*r,z),a1)
        need(end.IsDone() and begin.IsDone(),'Cannot construct capsule arcs')
        wire=BRepBuilderAPI_MakeWire(BRepBuilderAPI_MakeEdge(a1,b1).Edge(),BRepBuilderAPI_MakeEdge(end.Value()).Edge(),BRepBuilderAPI_MakeEdge(b2,a2).Edge(),BRepBuilderAPI_MakeEdge(begin.Value()).Edge());need(wire.IsDone(),'Invalid capsule wire')
        face=BRepBuilderAPI_MakeFace(wire.Wire());need(face.IsDone(),'Invalid capsule face')
        return solid(BRepPrimAPI_MakePrism(face.Face(),gp_Vec(0,0,h)).Shape())
    stage=Path(tempfile.mkdtemp(prefix='.manufacturing84-',dir=destination.parent))
    try:
        (stage/'original_job.json').write_bytes(spec_bytes)
        # The portable replay copy points to the captured operation CSVs.
        replay_spec={**spec,'operations':[dict(op,csv=f'operation_{i:03d}.csv') for i,(op,*_) in enumerate(ops,1)]}
        replay_bytes=(json.dumps(replay_spec,indent=2,allow_nan=False)+'\n').encode('utf-8')
        (stage/'job.json').write_bytes(replay_bytes)
        stock=solid(BRepPrimAPI_MakeBox(gp_Pnt(0,0,-dims[2]),*dims).Shape());start=volume(stock);tol=max(1e-7,math.prod(dims)*1e-9)
        need(abs(start-math.prod(dims))<=tol,'Initial stock volume mismatch')
        def save(name,shape):
            p=stage/name;need(BRepTools.Write_s(shape,str(p)),'B-rep write failed');return digest(p.read_bytes())
        previous_sha=save('stock_000.brep',stock);previous=start;rows=[]
        for i,(op,data,sweeps,distance,seconds) in enumerate(ops,1):
            # Each operation uses the preceding result, never a fresh box.
            before=previous;nonair=0
            for a,b in sweeps:
                tool=cutter(a,b,op['radius']);cut=BRepAlgoAPI_Cut(stock,tool);cut.SetNonDestructive(True);cut.Build();need(cut.IsDone(),'Stock Boolean failed');candidate=solid(cut.Shape());after=volume(candidate)
                need(math.isfinite(after) and tol<after<=previous+tol,'Stock volume is invalid or increased');nonair+=previous-after>tol;previous=after;stock=candidate
            need(before-previous>tol,'Operation removed no material: '+op['id'])
            csv_name=f'operation_{i:03d}.csv';(stage/csv_name).write_bytes(data);name=f'stock_{i:03d}.brep';new_sha=save(name,stock)
            rows.append({'id':op['id'],'csv_file':csv_name,'csv_sha256':digest(data),'input_stock_sha256':previous_sha,'output_stock_file':name,'output_stock_sha256':new_sha,'initial_mm3':before,'remaining_mm3':previous,'removed_mm3':before-previous,'sweeps':len(sweeps),'material_removing_sweeps':nonair,'distance_mm':distance,'nominal_seconds':seconds,'fixture_boxes_checked':len(spec['fixtures'])});previous_sha=new_sha
        receipt={'schema':'cadworkbench.manufacturing-job-result.v1','scope':SCOPE,'formal_approval':False,'original_job_sha256':digest(spec_bytes),'job_sha256':digest(replay_bytes),'initial_mm3':start,'remaining_mm3':previous,'total_removed_mm3':start-previous,'operations':rows,'files':{p.name:digest(p.read_bytes()) for p in sorted(stage.iterdir())}}
        (stage/'receipt.json').write_text(json.dumps(receipt,indent=2,allow_nan=False)+'\n',encoding='utf-8')
        # Reserve an unused directory; never replace an existing job or source.
        destination.mkdir()
        for p in stage.iterdir():
            with (destination/p.name).open('xb') as f:f.write(p.read_bytes())
        return receipt
    finally:shutil.rmtree(stage)


def verify(path):
    path=Path(path);receipt=strict_json(bounded_read(path/'receipt.json',1024*1024));need(receipt.get('schema')=='cadworkbench.manufacturing-job-result.v1' and receipt.get('formal_approval') is False,'Invalid receipt scope')
    rows=receipt['operations'];need(isinstance(rows,list) and 1<=len(rows)<=MAX_OPERATIONS,'Invalid receipt operation count')
    expected={'job.json','original_job.json','stock_000.brep'}|{f'{prefix}_{i:03d}.{ext}' for i in range(1,len(rows)+1) for prefix,ext in [('stock','brep'),('operation','csv')]}
    files=receipt['files'];need(set(files)==expected and {p.name for p in path.iterdir()}==expected|{'receipt.json'},'Output inventory mismatch')
    for name,sha in files.items():
        p=path/name;need(p.is_file() and not p.is_symlink() and digest(bounded_read(p,96*1024*1024))==sha,'Output hash mismatch: '+name)
    need(receipt['job_sha256']==files['job.json'] and receipt['original_job_sha256']==files['original_job.json'],'Job hash mismatch')
    _,replay_spec,_,ops=prepare(path/'job.json')
    original=strict_json(bounded_read(path/'original_job.json',256*1024))
    need(replay_spec=={**original,'operations':[dict(op,csv=f'operation_{i:03d}.csv') for i,op in enumerate(original['operations'],1)]} and len(ops)==len(rows),'Job snapshot mapping mismatch')
    prior=files['stock_000.brep'];previous=num(receipt['initial_mm3'],0,1e9)
    for i,row in enumerate(rows,1):
        csv_name=f'operation_{i:03d}.csv';stock_name=f'stock_{i:03d}.brep'
        need(row['id']==ops[i-1][0]['id'],'Operation ID mismatch')
        need(row['csv_file']==csv_name and row['output_stock_file']==stock_name and row['csv_sha256']==files[csv_name] and row['input_stock_sha256']==prior and row['output_stock_sha256']==files[stock_name],'Operation hash chain mismatch')
        a,b,c=[num(row[k],0,1e9) for k in ('initial_mm3','remaining_mm3','removed_mm3')];need(a==previous and 0<b<a and abs(a-b-c)<=1e-7,'Volume chain mismatch');previous=b;prior=files[stock_name]
    need(previous==receipt['remaining_mm3'] and abs(receipt['initial_mm3']-previous-receipt['total_removed_mm3'])<=1e-7,'Job volume mismatch')
    return receipt


def main():
    p=argparse.ArgumentParser(description=__doc__);sub=p.add_subparsers(dest='action',required=True)
    r=sub.add_parser('replay');r.add_argument('job',type=Path);r.add_argument('--output',type=Path,required=True)
    v=sub.add_parser('verify');v.add_argument('output',type=Path)
    a=p.parse_args()
    try: result=replay(a.job,a.output) if a.action=='replay' else verify(a.output);print(json.dumps(result,indent=2,allow_nan=False))
    except Exception as exc:p.exit(1,f'ERROR: {exc}\n')

if __name__=='__main__':main()
