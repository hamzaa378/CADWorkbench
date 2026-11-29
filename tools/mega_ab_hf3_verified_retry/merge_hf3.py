#!/usr/bin/env python3
"""Merge the actual original HF2 UI report with one focused HF3 retry.
No report is fabricated; BLOCKED/FAIL remains nonpassing. Keep both raw ZIPs.
"""
import argparse, collections, json, zipfile
from pathlib import Path
from retry_hf3 import sha,MANIFEST,EXE,ORIGINAL_RUNNER,FOCUSED
BASELINE_SHA='9ee5892c707d900477f7daaea2cae971b982ede6aa87deb042f3ad029acf4cf0'

def load(p,runner):
    with zipfile.ZipFile(p) as z:
        if z.testzip() is not None:raise ValueError('Evidence ZIP CRC failure')
        names=z.namelist()
        if len(set(names))!=len(names):raise ValueError('Duplicate archive member')
        reports=[n for n in names if n.endswith('/report.json') and n.count('/')==1]
        if len(reports)!=1:raise ValueError('Missing or ambiguous report')
        prefix=reports[0].rsplit('/',1)[0]+'/'
        report=json.loads(z.read(reports[0]));gate=json.loads(z.read(prefix+'native_gate.json'))
        if report.get('schema')!='cad-delta65-candidate-v1' or report.get('runnerSha256')!=runner:raise ValueError('Wrong report runner/schema')
        for doc in (report,gate):
            if doc.get('sourceManifestSha256')!=MANIFEST or doc.get('executableSha256')!=EXE:raise ValueError('Wrong HF2 evidence identity')
        if gate.get('ctestCount')!=130 or any(gate.get(k)!='PASS' for k in ('nativeConfigure','nativeBuild','nativeCTest')):raise ValueError('No native PASS receipt')
        ids=report['selected'];rows=report['results'];actual=[x['id'] for x in rows]
        if len(ids)!=len(set(ids)) or actual!=ids or any(x.get('status') not in ('PASS','FAIL','BLOCKED') for x in rows):raise ValueError('Missing, duplicate or invalid result')
        if dict(collections.Counter(x['status'] for x in rows))!=report['counts']:raise ValueError('Wrong report counts')
        for row in rows:
            if row['status']=='PASS' and prefix+row['id']+'/final.png' not in names:raise ValueError('PASS lacks final screenshot')
        return report,gate

def merge(base,retry):
    if sha(base)!=BASELINE_SHA:raise ValueError('Original evidence ZIP differs from uploaded baseline')
    a,ga=load(base,ORIGINAL_RUNNER);b,gb=load(retry,sha(Path(__file__).with_name('retry_hf3.py')))
    if ga!=gb:raise ValueError('Native receipts differ')
    ids=a['planned_inventory']
    if len(ids)!=44 or len(set(ids))!=44 or a['selected']!=ids or b['planned_inventory']!=ids or b['selected']!=list(FOCUSED):raise ValueError('Wrong scenario coverage')
    if set(x['id'] for x in a['results'] if x['status']!='PASS')!=set(FOCUSED):raise ValueError('Original nonpassing set changed')
    updated={x['id']:x for x in b['results']};rows=[{**updated.get(x['id'],x),'evidence_run':'HF3 retry' if x['id'] in updated else 'HF2 original'} for x in a['results']]
    counts=dict(collections.Counter(x['status'] for x in rows))
    return {'schema':'megaab-hf3-merged-ui-evidence-v1','sourceManifestSha256':MANIFEST,'executableSha256':EXE,'originalEvidenceSha256':sha(base),'retryEvidenceSha256':sha(retry),'counts':counts,'expected':44,'complete_pass':counts=={'PASS':44},'formal_approval':False,'scope':'Scoped combined UI evidence, not full industrial qualification','results':rows}

def main():
    p=argparse.ArgumentParser();p.add_argument('--baseline',type=Path,required=True);p.add_argument('--retry',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();r=merge(a.baseline,a.retry)
    with a.output.open('x',encoding='utf-8') as f:json.dump(r,f,indent=2);f.write('\n')
    print(json.dumps({k:r[k] for k in ('expected','counts','complete_pass')},indent=2));return 0 if r['complete_pass'] else 3
if __name__=='__main__':raise SystemExit(main())
