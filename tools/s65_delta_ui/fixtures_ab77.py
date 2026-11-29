"""Native CTest-generated fixtures for consolidated A+B acceptance."""
import argparse,json
from pathlib import Path
from fixtures65 import sha
NAMES={'indexed_boundary':1,'nested_tree':3,'live_cylinder':2,'linked_motion':3}
EXPECTED={n+s for n in NAMES for s in ('.cadscene','.json')}
def inventory(folder):
    if {p.name for p in folder.iterdir()}!=EXPECTED:raise ValueError('AB fixture inventory incomplete or extra')
    result={}
    for n,count in NAMES.items():
        scene=folder/(n+'.cadscene');meta=folder/(n+'.json')
        for p in (scene,meta):
            if not p.is_file() or p.is_symlink() or not p.stat().st_size:raise ValueError('Invalid fixture '+str(p))
            result[p.name]=sha(p)
        data=json.loads(scene.read_text(encoding='utf-8-sig'));m=json.loads(meta.read_text(encoding='utf-8-sig'))
        parts=data.get('parts',[]);ids={p['id'] for p in parts}
        if data.get('schema')!='cadworkbench.scene.v24' or len(parts)!=count or len(ids)!=count or m.get('count')!=count or any(not p.get('brep') or not p.get('geometry_token') for p in parts):raise ValueError('Invalid fixture contents '+n)
        if n=='indexed_boundary' and m.get('indices')!='1,2,3,4':raise ValueError(n)
        if n=='nested_tree' and m.get('root') not in ids:raise ValueError(n)
        if n=='live_cylinder' and (any(type(m.get(k)) is not int or m[k]<1 for k in ('parent_face','child_face')) or len(data.get('live_articulated_mates',{}).get('joints',[]))!=1):raise ValueError(n)
        if n=='linked_motion' and (m.get('end')!=2 or not data.get('motion_links_64')):raise ValueError(n)
    return result

def validate(folder,index,digest):
    if sha(index)!=digest or json.loads(index.read_text(encoding='utf-8-sig'))!=inventory(folder):raise ValueError('AB fixture index or bytes mismatch')
    return True
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('folder',type=Path);p.add_argument('index',type=Path);a=p.parse_args()
    with a.index.open('x',encoding='utf-8') as f:json.dump(inventory(a.folder),f,indent=2);f.write('\n')
    print('PASS: 8 native AB fixture files indexed')
