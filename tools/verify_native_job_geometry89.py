#!/usr/bin/env python3
"""Optional independent OCP audit of native job B-reps and stage containment.
Not a replay of cutter geometry, signature check, or manufacturing approval.
"""
import argparse
import json
import math
from pathlib import Path
import tempfile
from verify_native_job88 import audit, read_json, require
from cadscene_inspect import read_scene


def audit_geometry(folder):
    # Use the established byte/receipt and motion-consistency gate first.
    folder=Path(folder)
    result=audit(folder)
    receipt,digest=read_json(folder/'receipt.json')
    inventory,payloads=read_scene(folder/'stock_stages.cadscene')
    require(digest==result['receipt_sha256'] and inventory['source_sha256']==result['scene_sha256'],'Bundle changed during geometry audit')
    try:
        from OCP.TopoDS import TopoDS_Shape
        from OCP.BRep import BRep_Builder
        from OCP.BRepTools import BRepTools
        from OCP.BRepCheck import BRepCheck_Analyzer
        from OCP.BRepGProp import BRepGProp
        from OCP.GProp import GProp_GProps
        from OCP.TopAbs import TopAbs_SOLID
        from OCP.TopExp import TopExp_Explorer
        from OCP.BRepAlgoAPI import BRepAlgoAPI_Cut
    except ImportError as exc:
        raise ValueError('Independent OCP kernel dependency unavailable; geometry not checked') from exc
    def volume(shape):
        props=GProp_GProps();BRepGProp.VolumeProperties_s(shape,props)
        return props.Mass()
    rows=[];prior=None;last=0.;expected=[receipt['initial_mm3']]+[r['remaining_mm3'] for r in receipt['operations']]
    with tempfile.TemporaryDirectory(prefix='cad89-geometry-') as temp:
        for i,((body,raw),claimed) in enumerate(zip(payloads,expected)):
            path=Path(temp)/'body.brep';path.write_bytes(raw);shape=TopoDS_Shape()
            require(BRepTools.Read_s(shape,str(path),BRep_Builder()) and not shape.IsNull(),'Cannot read stage B-rep')
            require(BRepCheck_Analyzer(shape).IsValid(),'Invalid stage B-rep')
            ex=TopExp_Explorer(shape,TopAbs_SOLID);count=0
            while ex.More():count+=1;ex.Next()
            require(count==1,'Stage must contain one solid')
            actual=volume(shape);tol=max(1e-6,abs(claimed)*1e-8)
            require(math.isfinite(actual) and actual>0 and abs(actual-claimed)<=tol,'Actual stage volume differs from receipt')
            added=0.
            if prior is not None:
                cut=BRepAlgoAPI_Cut(shape,prior);cut.SetNonDestructive(True);cut.Build()
                require(cut.IsDone(),'Stage containment Boolean failed')
                added=abs(volume(cut.Shape()));require(math.isfinite(added) and added<=max(tol,last*1e-8),'Later stage adds material outside prior stock')
                require(last-actual>tol,'No measurable stock removal at stage')
            rows.append({'stage':i,'body_id':body['id'],'actual_mm3':actual,'claimed_mm3':claimed,'added_outside_prior_mm3':added})
            prior=shape;last=actual
    require(audit(folder)==result,'Bundle changed during geometry audit')
    return {**result,'status':'GEOMETRY_CONSISTENT_UNISSUED','stages':rows,'scope':'Independent OCP stage validity, actual volumes and containment, plus byte and declared path consistency. Not cutter replay, signature authentication or machining approval.'}


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('bundle',type=Path);args=p.parse_args()
    try:print(json.dumps(audit_geometry(args.bundle),indent=2))
    except Exception as exc:p.exit(1,f'ERROR: {exc}\n')

if __name__=='__main__':main()
