"""Check the exact native C83 fixture inventory and pin its bytes to the build gate."""
import argparse,json
from pathlib import Path
from fixtures65 import sha
NAMES={'seam_pair':2,'sheet_recipe':1,'rotated_bore':1,'comparison':2,'variable_fillet':1}
def inventory(folder):
    if {p.name for p in folder.iterdir()}!={n+'.cadscene' for n in NAMES}:raise ValueError('C83 fixture inventory differs')
    result={}
    for name,count in NAMES.items():
        p=folder/(name+'.cadscene')
        if not p.is_file() or p.is_symlink():raise ValueError('Invalid fixture '+name)
        d=json.loads(p.read_text(encoding='utf-8-sig'));parts=d.get('parts',[])
        if d.get('schema')!='cadworkbench.scene.v24' or d.get('units')!='mm' or len(parts)!=count or len({x['id'] for x in parts})!=count or any(not x.get('brep') or not x.get('geometry_token') for x in parts):raise ValueError('Invalid fixture content '+name)
        if name=='seam_pair' and any(x.get('body_type')!='surface' for x in parts):raise ValueError(name)
        if name=='variable_fillet' and not any(x.get('operation')=='Variable-radius edge fillet' for x in parts[0].get('shape_feature_tree',{}).get('nodes',[])):raise ValueError(name)
        result[p.name]=sha(p)
    return result
def validate(folder,index,digest):
    if sha(index)!=digest or json.loads(index.read_text(encoding='utf-8-sig'))!=inventory(folder):raise ValueError('C83 fixture hash mismatch')
    return True
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('folder',type=Path);a.add_argument('index',type=Path);v=a.parse_args()
    with v.index.open('x',encoding='utf-8') as f:json.dump(inventory(v.folder),f,indent=2)
    print('PASS: five native C83 fixture scenes indexed')
