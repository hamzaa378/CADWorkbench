"""Strictly merge actual original and focused HF1 evidence; no formal approval."""
import argparse,collections,json,zipfile
from pathlib import Path
from retry_d90_hf1 import BASE,EXE,MANIFEST,TARGETS,load,sha

def merge(base,retry,source):
    d=load(source);import merge_d90 as original
    if sha(base)!=BASE:raise ValueError('Original D90 evidence mismatch')
    rows,gate=original.load(base,source)
    if [x['id'] for x in rows]!=list(d.CASES) or tuple(x['id'] for x in rows if x['status']!='PASS')!=TARGETS or any(x['status']!='BLOCKED' for x in rows if x['id'] in TARGETS):raise ValueError('Unexpected original inventory')
    if gate['executableSha256']!=EXE or gate['sourceManifestSha256']!=MANIFEST:raise ValueError('Wrong original gate identity')
    with zipfile.ZipFile(retry) as z:
        names=z.namelist()
        if len(names)!=len(set(names)) or z.testzip() is not None:raise ValueError('Invalid retry archive')
        reports=[n for n in names if n.count('/')==1 and n.endswith('/report.json')]
        if len(reports)!=1:raise ValueError('Missing unique retry report')
        prefix=reports[0].rsplit('/',1)[0]+'/'
        r=json.loads(z.read(reports[0]));g=json.loads(z.read(prefix+'native_gate.json'))
        if g!=gate or any(r.get(k)!=g.get(k) for k in ('sourceManifestSha256','executableSha256')):raise ValueError('Retry native gate differs')
        if r.get('schema')!='cad-delta65-candidate-v1' or r.get('runnerSha256')!=sha(Path(__file__).with_name('retry_d90_hf1.py')) or r.get('planned_inventory')!=list(d.CASES) or r.get('selected')!=list(TARGETS) or r.get('formal_approval') is not False:raise ValueError('Unexpected retry provenance or inventory')
        rr=r['results'];counts=dict(collections.Counter(x['status'] for x in rr))
        if [x['id'] for x in rr]!=list(TARGETS) or not set(counts)<= {'PASS','BLOCKED','FAIL'} or counts!=r['counts']:raise ValueError('Invalid retry coverage/counts')
        required={TARGETS[0]:['final.png','rectangular_profile_readback.txt','review_bundle/job.json','review_bundle/receipt.json','review_bundle/stock_stages.cadscene','stock_reopened.cadscene'],TARGETS[1]:['final.png','datum.json','datum_source.cadscene','datum_unchanged.cadscene']}
        for row in rr:
            if row['status']=='PASS' and any(prefix+row['id']+'/'+n not in names for n in required[row['id']]):raise ValueError('Required passing case evidence missing: '+row['id'])
    combined={x['id']:{**x,'evidence':Path(base).name} for x in rows}
    for row in rr:combined[row['id']]={**row,'evidence':Path(retry).name}
    result=list(combined.values());counts=dict(collections.Counter(x['status'] for x in result))
    return {'schema':'megad90-hf1-merged-ui-v1','sourceManifestSha256':MANIFEST,'executableSha256':EXE,'expected':len(d.CASES),'counts':counts,'complete_pass':counts=={'PASS':len(d.CASES)},'formal_approval':False,'evidenceSha256':[sha(base),sha(retry)],'results':result}

def main():
    a=argparse.ArgumentParser();a.add_argument('--source',type=Path,required=True);a.add_argument('--base',type=Path,required=True);a.add_argument('--retry',type=Path,required=True);a.add_argument('--output',type=Path,required=True);v=a.parse_args();result=merge(v.base,v.retry,v.source)
    with v.output.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps({k:result[k] for k in ('expected','counts','complete_pass')},indent=2));return 0 if result['complete_pass'] else 3
if __name__=='__main__':raise SystemExit(main())
