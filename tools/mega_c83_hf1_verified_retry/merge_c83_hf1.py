#!/usr/bin/env python3
"""Merge exact original 50 PASS cases with the three externally corrected retries."""
import argparse, collections, json, zipfile
from pathlib import Path
from retry_c83_hf1 import BASELINE,MANIFEST,EXE,TARGETS,sha,import_source

def load_retry(path,gate,inventory):
    with zipfile.ZipFile(path) as z:
        names=z.namelist()
        if z.testzip() is not None or len(names)!=len(set(names)):raise ValueError('Damaged or duplicate archive')
        reports=[n for n in names if n.count('/')==1 and n.endswith('/report.json')]
        if len(reports)!=1:raise ValueError('Expected exactly one root report')
        pre=reports[0].rsplit('/',1)[0]+'/'
        report=json.loads(z.read(reports[0]));receipt=json.loads(z.read(pre+'native_gate.json'))
        if receipt!=gate:raise ValueError('Retry gate differs')
        if report.get('schema')!='cad-delta65-candidate-v1' or report.get('runnerSha256')!=sha(Path(__file__).with_name('retry_c83_hf1.py')):raise ValueError('Wrong HF1 runner')
        if report.get('sourceManifestSha256')!=MANIFEST or report.get('executableSha256')!=EXE or report.get('planned_inventory')!=inventory:raise ValueError('Retry identity or inventory mismatch')
        rows=report['results']
        if report.get('selected')!=list(TARGETS) or [x['id'] for x in rows]!=list(TARGETS) or any(x['status'] not in ('PASS','FAIL','BLOCKED') for x in rows):raise ValueError('Retry coverage invalid')
        if report.get('counts')!=dict(collections.Counter(x['status'] for x in rows)):raise ValueError('Retry counts invalid')
        for row in rows:
            if row['status']=='PASS':
                p=pre+row['id']+'/final.png'
                if p not in names or not z.read(p).startswith(b'\x89PNG\r\n\x1a\n'):raise ValueError('Missing PASS screenshot')
        return rows

def merge(baseline,retry,source):
    if sha(baseline)!=BASELINE:raise ValueError('Wrong original evidence ZIP')
    c=import_source(source)
    import merge_c83 as original
    rows,gate=original.load(baseline,source)
    inv=list(c.CASES)
    if [x['id'] for x in rows]!=inv or tuple(x['id'] for x in rows if x['status']!='PASS')!=TARGETS or gate['sourceManifestSha256']!=MANIFEST or gate['executableSha256']!=EXE:raise ValueError('Wrong baseline coverage/identity')
    retry_rows=load_retry(retry,gate,inv)
    updates={x['id']:x for x in retry_rows}
    result=[{**updates.get(x['id'],x),'evidence':retry.name if x['id'] in updates else baseline.name} for x in rows]
    counts=dict(collections.Counter(x['status'] for x in result))
    return {'schema':'megac83-hf1-merged-ui-v1','sourceManifestSha256':MANIFEST,'executableSha256':EXE,'expected':len(inv),'counts':counts,'complete_pass':counts=={'PASS':len(inv)},'formal_approval':False,'scope':'Scoped C83 acceptance; not industrial qualification','evidenceSha256':[sha(baseline),sha(retry)],'results':result}

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);p.add_argument('--baseline',type=Path,required=True);p.add_argument('--retry',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();result=merge(a.baseline,a.retry,a.source)
    with a.output.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps({k:result[k] for k in ('counts','expected','complete_pass')},indent=2));raise SystemExit(0 if result['complete_pass'] else 3)
