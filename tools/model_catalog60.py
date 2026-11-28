#!/usr/bin/env python3
"""Generate/compare a bounded, byte-verified local catalogue of .cadmodel files.
No author authentication, cloud access or live CAD occurrence updates.
"""
import argparse, hashlib, json
from pathlib import Path
from model_package53 import read
MAX_FILES = 1024

def scan(root):
    root=Path(root)
    if root.is_symlink() or not root.is_dir(): raise ValueError('Choose a normal library folder')
    paths=[]
    for p in root.iterdir():
        if p.suffix.lower()=='.cadmodel':
            paths.append(p)
            if len(paths)>MAX_FILES: raise ValueError('Catalogue exceeds 1024 packages')
    rows=[]; errors=[]
    for p in sorted(paths,key=lambda x:x.name):
        try:
            h,scene=read(p)
            # Digest the complete declared revision metadata + validated payload digest.
            # This is a deterministic content identity, not a signature or family UUID.
            revision=hashlib.sha256(json.dumps(h,sort_keys=True,ensure_ascii=True,separators=(',',':')).encode()).hexdigest()
            rows.append({'file':p.name,'revision':revision,'name':h['name'],'author':h['author'],'version':h['version'],'license':h['license'],'scene_sha256':h['sha256'],'bytes':len(scene)})
        except (OSError,ValueError,UnicodeError,TypeError) as e: errors.append({'file':p.name,'reason':str(e)})
    families={}
    for r in rows: families.setdefault((r['author'],r['name'],r['version']),[]).append(r)
    conflicts=[]
    for (author,name,version),group in families.items():
        if len({r['revision'] for r in group})>1:
            conflicts.append({'author':author,'name':name,'version':version,'files':[r['file'] for r in group]})
    return {'schema':'cad-model-catalog-60-v1','rows':rows,'conflicts':conflicts,'rejected':errors,'authenticated':False}

def write_new(path,data):
    with Path(path).open('x',encoding='utf-8') as f: json.dump(data,f,ensure_ascii=True,indent=2);f.write('\n')

def compare(before,after):
    for cat in (before,after):
        if cat.get('schema')!='cad-model-catalog-60-v1' or not isinstance(cat.get('rows'),list) or len(cat['rows'])>MAX_FILES: raise ValueError('Invalid catalogue')
    a={r['file']:r['revision'] for r in before['rows']};b={r['file']:r['revision'] for r in after['rows']}
    if len(a)!=len(before['rows']) or len(b)!=len(after['rows']):raise ValueError('Duplicate catalogue path')
    return {'added':sorted(b.keys()-a.keys()),'removed':sorted(a.keys()-b.keys()),'changed':sorted(k for k in a.keys()&b.keys() if a[k]!=b[k]),'unchanged':sorted(k for k in a.keys()&b.keys() if a[k]==b[k])}

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('folder',type=Path);p.add_argument('--output',type=Path);p.add_argument('--previous',type=Path);args=p.parse_args();cat=scan(args.folder)
    if args.output:write_new(args.output,cat)
    if args.previous:
        if args.previous.stat().st_size>8*1024*1024:raise ValueError('Prior catalogue too large')
        print(json.dumps(compare(json.loads(args.previous.read_text(encoding='utf-8')),cat),indent=2))
    else:print(json.dumps(cat,indent=2))
    return 2 if cat['conflicts'] or cat['rejected'] else 0
if __name__=='__main__':raise SystemExit(main())
