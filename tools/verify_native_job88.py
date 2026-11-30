#!/usr/bin/env python3
"""Read-only native manufacturing bundle consistency check; not authentication or machining approval."""
import argparse
import csv
import io
import hashlib
import json
import math
from pathlib import Path
from cadscene_inspect import read_scene, unique_object
from manufacturing_job84 import parse_moves, COLUMNS


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def read_json(path):
    require(path.is_file() and not path.is_symlink(), f'Invalid bundle member: {path.name}')
    with path.open('rb') as f:
        data = f.read(1024 * 1024 + 1)
    require(len(data) <= 1024 * 1024, f'Oversized {path.name}')
    root = json.loads(data, object_pairs_hook=unique_object, parse_constant=lambda v: (_ for _ in ()).throw(ValueError(v)))
    require(isinstance(root, dict), f'Expected object in {path.name}')
    return root, hashlib.sha256(data).hexdigest()


def number(v):
    return type(v) in (int, float) and math.isfinite(v)


def close(a,b):
    return number(a) and number(b) and math.isclose(a,b,rel_tol=1e-10,abs_tol=1e-7)


def audit(folder):
    folder = Path(folder)
    require(folder.is_dir() and not folder.is_symlink(), 'Require a normal bundle directory')
    require({p.name for p in folder.iterdir()} == {'job.json','receipt.json','stock_stages.cadscene'}, 'Unexpected or missing bundle files')
    job, job_hash = read_json(folder/'job.json')
    receipt, receipt_hash = read_json(folder/'receipt.json')
    scene_path = folder/'stock_stages.cadscene'
    require(scene_path.is_file() and not scene_path.is_symlink(), 'Invalid stock scene')
    scene, _ = read_scene(scene_path)
    require(job.get('schema') == 'cadworkbench.native-manufacturing-job.v1' and job.get('units') == 'mm', 'Unexpected job schema')
    require(receipt.get('schema') == 'cadworkbench.native-job-receipt.v1' and receipt.get('status') == 'UNISSUED', 'Unexpected receipt scope')
    require(receipt.get('job_sha256') == job_hash and receipt.get('scene_sha256') == scene['source_sha256'], 'Job or scene byte hash mismatch')
    ops, results, bodies = job.get('operations'), receipt.get('operations'), scene['bodies']
    require(isinstance(ops,list) and isinstance(results,list) and 1 <= len(ops) <= 16 and len(ops)==len(results) and len(bodies)==len(ops)+1, 'Stage inventory mismatch')
    fixtures=job.get('fixtures');require(isinstance(fixtures,list) and len(fixtures)<=64 and receipt.get('fixture_count')==len(fixtures), 'Fixture count mismatch')
    stock=job.get('stock');require(isinstance(stock,dict), 'Invalid stock binding')
    if 'body_id' in stock:
        require(bool(stock.get('body_id')) and bool(stock.get('geometry_token')) and receipt.get('source_body_id')==stock['body_id'] and receipt.get('source_geometry_token')==stock['geometry_token'], 'Pinned stock mismatch')
    else:
        dims=[stock.get(k) for k in ('width','length','thickness')]
        require(all(number(v) and 0<v<=1000 for v in dims) and close(math.prod(dims),receipt.get('initial_mm3')) and receipt.get('source_body_id')=='' and receipt.get('source_geometry_token')=='', 'Rectangular stock mismatch')
    last=receipt.get('initial_mm3');require(number(last) and last>0, 'Invalid initial volume')
    ids=set()
    for i,(op,row) in enumerate(zip(ops,results)):
        require(isinstance(op,dict) and isinstance(row,dict) and isinstance(op.get('id'),str) and op['id'] and op['id'].casefold() not in ids and row.get('id')==op['id'], 'Operation identity mismatch')
        ids.add(op['id'].casefold())
        require(row.get('input_body_id')==bodies[i]['id'] and row.get('output_body_id')==bodies[i+1]['id'] and bodies[i]['body_type']=='solid' and bodies[i+1]['body_type']=='solid', 'Broken body revision chain')
        next_vol=row.get('remaining_mm3');removed=row.get('removed_mm3')
        require(close(row.get('input_mm3'),last) and number(next_vol) and 0<next_vol<last and close(removed,last-next_vol), 'Broken volume accounting')
        moves=op.get('moves');require(isinstance(moves,list) and 1<=len(moves)<=511 and isinstance(moves[-1],list) and len(moves[-1])==5, 'Invalid move inventory')
        require(all(isinstance(m,list) and len(m)==5 and isinstance(m[0],str) and all(number(v) for v in m[1:]) for m in moves),'Invalid move row')
        extra=int(moves[-1][1]!=0 or moves[-1][2]!=0)
        safe,depth=op.get('safe_z'),op.get('max_depth')
        require(number(safe) and 1<=safe<=1000 and number(depth) and 0<depth<=1000,'Invalid motion envelope')
        if extra: require(number(op.get('home_rate')),'Missing home rate')
        path_rows=moves+([['RAPID_XY',0,0,safe,op['home_rate']]] if extra else [])
        stream=io.StringIO(newline='');writer=csv.writer(stream);writer.writerow(COLUMNS)
        writer.writerows(m+['UNISSUED_NOMINAL'] for m in path_rows)
        _,_,distance,seconds=parse_moves(stream.getvalue().encode(),safe,depth)
        require(close(row.get('distance_mm'),distance) and close(row.get('nominal_seconds'),seconds),'Recomputed path metrics mismatch')
        require(row.get('moves_including_home')==len(moves)+extra, 'Return-home move count mismatch')
        require(number(row.get('nominal_seconds')) and row['nominal_seconds']>0 and number(row.get('distance_mm')) and row['distance_mm']>0, 'Invalid nominal metrics')
        last=next_vol
    require(close(last,receipt.get('remaining_mm3')), 'Final volume mismatch')
    return {'status':'CONSISTENT_UNISSUED','job_sha256':job_hash,'scene_sha256':scene['source_sha256'],'receipt_sha256':receipt_hash,'operations':len(ops),'stock_bodies':len(bodies),'initial_mm3':receipt['initial_mm3'],'remaining_mm3':last,'scope':'Byte hashes and declared stage/volume consistency only; not signature authentication, B-rep validity, replay or manufacturing approval.'}


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('bundle',type=Path);args=p.parse_args()
    try:
        print(json.dumps(audit(args.bundle),indent=2))
    except (ValueError,OSError,TypeError,KeyError,OverflowError,RecursionError) as exc:
        p.exit(1,f'ERROR: {exc}\n')


if __name__=='__main__':main()
