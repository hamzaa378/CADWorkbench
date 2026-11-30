"""Pin the native-generated D90 drawing fixture. Never generate synthetic acceptance files."""
import argparse,json
from pathlib import Path
from fixtures65 import sha

def inventory(folder):
    expected={'inspection.cadscene':1,'planar_pair.cadscene':3}
    if {p.name for p in folder.iterdir()}!=set(expected):raise ValueError('D90 fixture inventory differs')
    result={}
    for name,count in expected.items():
        p=folder/name
        if not p.is_file() or p.is_symlink():raise ValueError('Invalid D90 fixture')
        scene=json.loads(p.read_text(encoding='utf-8-sig'));parts=scene.get('parts',[])
        if scene.get('schema')!='cadworkbench.scene.v24' or len(parts)!=count or len({q['id'] for q in parts})!=count or any(not q.get('brep') or not q.get('geometry_token') for q in parts):raise ValueError('Invalid D90 fixture scene '+name)
        if name=='inspection.cadscene' and not parts[0].get('drawing_settings'):raise ValueError('Missing drawing settings')
        if name=='planar_pair.cadscene' and (not all(q.get('component_definition_id') for q in parts[:2]) or parts[2].get('visible') is not False):raise ValueError('Invalid planar fixture')
        result[name]=sha(p)
    return result

def validate(folder,index,digest):
    if sha(index)!=digest or json.loads(index.read_text(encoding='utf-8-sig'))!=inventory(folder):raise ValueError('D90 fixture mismatch')
    return True
if __name__=='__main__':
    a=argparse.ArgumentParser();a.add_argument('folder',type=Path);a.add_argument('index',type=Path);v=a.parse_args()
    with v.index.open('x',encoding='utf-8') as f:json.dump(inventory(v.folder),f,indent=2)
    print('PASS: D90 native drawing and planar fixtures indexed')
