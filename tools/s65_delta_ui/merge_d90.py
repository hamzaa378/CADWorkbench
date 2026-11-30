"""Merge a full 61-case D90 run with focused retries of its nonpassing cases."""
import argparse,collections,json,zipfile
from pathlib import Path
from fixtures65 import sha
from run_mega_d90 import CASES, PROTECTED
ROOT=Path(__file__).resolve().parents[2]

def load(path,source):
    with zipfile.ZipFile(path) as z:
        names=z.namelist()
        if z.testzip() is not None or len(set(names))!=len(names):raise ValueError('Damaged or duplicate ZIP members')
        reports=[n for n in names if n.count('/')==1 and n.endswith('/report.json')]
        if len(reports)!=1:raise ValueError('Expected one report')
        prefix=reports[0].rsplit('/',1)[0]+'/'
        report=json.loads(z.read(reports[0]));gate=json.loads(z.read(prefix+'native_gate.json'))
        if report.get('schema')!='cad-delta65-candidate-v1' or report.get('runnerSha256')!=sha(source/'tools/s65_delta_ui/run_mega_d90.py'):raise ValueError('Wrong runner identity')
        if gate.get('megaCIntegration')!=83 or gate.get('megaDIntegration')!=90 or gate.get('executableSha256')==PROTECTED or not gate.get('d90FixtureIndexSha256') or gate.get('ctestCount')!=130 or any(gate.get(k)!='PASS' for k in ('nativeConfigure','nativeBuild','nativeCTest')):raise ValueError('No fresh D90 native PASS gate')
        if gate.get('sourceManifestSha256')!=sha(source/'SHA256SUMS.txt') or any(report.get(k)!=gate.get(k) for k in ('sourceManifestSha256','executableSha256')):raise ValueError('Source or executable identity mismatch')
        if report.get('planned_inventory')!=list(CASES):raise ValueError('Wrong scenario inventory')
        rows=report['results'];ids=report['selected'];actual=[x['id'] for x in rows]
        if not ids or actual!=ids or len(set(ids))!=len(ids) or not set(ids)<=set(CASES) or any(x['status'] not in ('PASS','BLOCKED','FAIL') for x in rows):raise ValueError('Invalid result coverage')
        if report['counts']!=dict(collections.Counter(x['status'] for x in rows)):raise ValueError('Counts differ')
        for x in rows:
            if x['status']=='PASS' and prefix+x['id']+'/final.png' not in names:raise ValueError('PASS screenshot missing')
        return rows,gate

def merge(paths,source=ROOT):
    rows,gate=load(paths[0],source)
    if [x['id'] for x in rows]!=list(CASES):raise ValueError('Start with the complete original run')
    current={x['id']:{**x,'evidence':paths[0].name} for x in rows}
    for path in paths[1:]:
        retry,g=load(path,source)
        if g!=gate:raise ValueError('Native receipts differ')
        for x in retry:
            if current[x['id']]['status']=='PASS':raise ValueError('Only retry nonpassing cases')
            current[x['id']]={**x,'evidence':path.name}
    rows=list(current.values());counts=dict(collections.Counter(x['status'] for x in rows))
    return {'schema':'megad90-merged-ui-v1','sourceManifestSha256':gate['sourceManifestSha256'],'executableSha256':gate['executableSha256'],'expected':len(CASES),'counts':counts,'complete_pass':counts=={'PASS':len(CASES)},'formal_approval':False,'evidenceSha256':[sha(p) for p in paths],'results':rows}
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('--evidence',nargs='+',type=Path,required=True);a.add_argument('--output',type=Path,required=True);v=a.parse_args();result=merge(v.evidence)
    with v.output.open('x',encoding='utf-8') as f:json.dump(result,f,indent=2);f.write('\n')
    print(json.dumps({k:result[k] for k in ('expected','counts','complete_pass')},indent=2));raise SystemExit(0 if result['complete_pass'] else 3)
