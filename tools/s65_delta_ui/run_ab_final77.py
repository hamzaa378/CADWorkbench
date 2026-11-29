#!/usr/bin/env python3
"""Consolidated live Windows gate; --plan-only is inventory, not acceptance."""
from pathlib import Path
import math
import run_delta65 as r
import run_mega_b_pass2 as b
from fixtures_ab77 import validate

BASE=dict(r.CASES)
base_gate=r.gate

def gate(path,source):
    data,exe=base_gate(path,source)
    validate(path.parent/'ab_ui_fixtures',path.parent/'ab_fixture_index.json',data['abFixtureIndexSha256'])
    return data,exe

def fixture(s,name):
    folder=Path(s.gate['executable']).resolve().parents[1]/'verification'/'ab_ui_fixtures'
    p=folder/(name+'.cadscene');m=r.read(folder/(name+'.json'))
    # Never edit fixture files: save a copy before doing any operations.
    s.reopen(p)
    path,parts=s.save_scene('fixture_copy',m['count'])
    return path,parts,m

def same_saved(a,b):
    x,y=r.read(a),r.read(b)
    for k in ('live_articulated_mates','motion_links_64'):
        r.w.require(x.get(k)==y.get(k),'Saved relationship changed: '+k)
    def receipts(doc):return {p['id']:p.get('subassembly_pattern_74') for p in doc['parts']}
    r.w.require(receipts(x)==receipts(y),'Subassembly receipts changed')

def indexed_boundary(s):
    start,base,m=fixture(s,'indexed_boundary')
    def open_indices(text):
        s.select(base[0]);s.menu('Create','Fill boundary by exact edge indices...')
        d=s.dialog('Indexed boundary patch');c=s.control(d,aid='S77EdgeIndices',name='Boundary edge indices',types={'Edit'});s.set_value(c,text);s.close_dialog(d,'OK')
    open_indices('1,1,2,3');s.msg('Indexed boundary patch','Invalid or repeated edge index.')
    cancelled,parts=s.save_scene('invalid_indices',1);r.unchanged(base,parts);same_saved(start,cancelled)
    open_indices(m['indices']);s.msg('Preview indexed boundary patch','2400','Cancel')
    cancelled,parts=s.save_scene('cancelled_indices',1);r.unchanged(base,parts)
    open_indices(m['indices']);s.msg('Preview indexed boundary patch','2400','Apply')
    path,after=s.save_scene('indexed_patch',2);r.w.require(any(p['name']=='Indexed Boundary Patch' for p in after),'Patch missing');r.unchanged(base,[p for p in after if p['id']==base[0]['id']]);r.undo_reopen(s,base,after,path)

def nested_circular(s):
    start,base,m=fixture(s,'nested_tree');root=next(p for p in base if p['id']==m['root']);step=[100,0,0,90,0,1,1]
    def review(count,button):
        s.select(root);s.menu('Assembly','Create / refresh reviewed rigid subassembly pattern...');s.accept('Subassembly pattern',[count]);s.accept('Subassembly pattern',[','.join(map(str,step))]);s.msg('Review rigid subassembly pattern','Reviewed rigid tree pattern',button)
    review(2,'No');cancelled,parts=s.save_scene('nested_cancel',3);r.unchanged(base,parts);same_saved(start,cancelled)
    review(2,'Yes');first,six=s.save_scene('nested_two',6)
    review(3,'Yes');final,nine=s.save_scene('nested_three',9)
    r.w.require({p['id'] for p in six}<={p['id'] for p in nine},'Resize lost retained IDs')
    receipts=[p['subassembly_pattern_74'] for p in nine if p.get('subassembly_pattern_74')];r.w.require(len(receipts)==6 and all(v['root']==root['id'] and v['step']==step and v['count']==3 for v in receipts),'Circular pattern receipts incorrect')
    r.undo_reopen(s,six,nine,final);same_saved(final,s.folder/'reopened.cadscene')

def live_cylinder(s):
    start,base,m=fixture(s,'live_cylinder')
    def review(button):
        s.menu('Assembly','Review geometry-bound live cylinder joints...');s.multiline('Geometry-bound live cylinder joints',f"1,{m['parent_face']},{m['child_face']}");s.accept('Live cylinder binding',[0]);s.msg('Confirm geometry-bound joints','geometry-bound live joints',button)
    review('No');cancelled,parts=s.save_scene('live_cancel',2);r.unchanged(base,parts);same_saved(start,cancelled)
    review('Yes');bound,parts=s.save_scene('live_bound',2)
    j=r.read(bound)['live_articulated_mates']['joints'][0];r.w.require(j['parent_radius_mm']==3 and j['child_radius_mm']==3 and abs(j['initial']-.3)<1e-7,'Saved live binding incorrect')
    s.menu('Assembly','Edit saved articulated joint driving coordinate...');s.choice('Edit mechanism driving coordinate',0);s.accept('Edit driven coordinate',[40]);s.accept('Articulated geometry clearance',[0]);s.accept('Review proposed articulated motion')
    final,moved=s.save_scene('live_moved',2);k=r.read(final)['live_articulated_mates']['joints'][0];child=next(p for p in moved if p['id']==k['child']);r.w.require(abs(k['initial']-math.radians(40))<1e-7 and abs(child['placement_x']-30)<1e-5 and abs(child['placement_y']-10)<1e-5,'Offset pivot drift or wrong drive coordinate')
    r.undo_reopen(s,parts,moved,final);same_saved(final,s.folder/'reopened.cadscene')

def linked_clearance(s):
    start,base,m=fixture(s,'linked_motion');s.menu('Assembly','Review adaptive all-solid motion clearance...')
    for v in (m['end'],3,9,0,1):s.accept('Adaptive motion clearance',[v])
    d=s.dialog('Adaptive all-solid motion clearance',timeout=120);report=s.report(d,'saved absolute transmission links verified');r.w.require('Adaptive all-solid review' in report and 'No continuous collision-free guarantee' in report,'Missing clearance qualification');s.close_dialog(d,'Close')
    final,after=s.save_scene('linked_readonly',3);r.unchanged(base,after);same_saved(start,final)

NEW={'AB77_indexed_boundary':indexed_boundary,'AB77_nested_circular':nested_circular,'AB77_live_cylinder':live_cylinder,'AB77_linked_clearance':linked_clearance}
INHERITED={'M66_face_boundary':b.face_boundary,'M67_69_tracked_parameters':b.tracked_parameters,'A2_atomic_sketch_batch':b.batch,'A2_explicit_profile_rebind':b.rebind,'A2_multiloop_cancel':b.cancel_multiloop,'A3_editable_multiloop_history':b.editable_history,'A4_reviewed_linear_pattern':b.reviewed_pattern,'B1_circular_resize':b.circular_resize,'B2_tilted_pattern':b.tilted_pattern}
if __name__=='__main__':
    r.CASES={**BASE,**INHERITED,**NEW};r.SMOKE=tuple(dict.fromkeys((*r.SMOKE,'D64_boundary_patch',*NEW)));r.gate=gate
    raise SystemExit(r.main(scope='Consolidated Mega A+B scoped candidate UI acceptance; not full industrial qualification',runner_path=Path(__file__)))
