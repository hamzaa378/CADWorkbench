#!/usr/bin/env python3
"""Candidate native UI acceptance for editable multi-loop history. Not executed by source checks."""
from pathlib import Path
import run_delta65 as r
from run_mega66_69 import face_boundary,tracked_parameters
from run_mega_a_pass2 import batch,rebind,cancel_multiloop

def editable_history(s):
    s.menu('Create','Create editable multi-loop from coordinates...')
    s.accept('Editable multi-loop coordinates');s.accept('Editable multi-loop coordinates',[10])
    s.msg('Editable multi-loop coordinates','Create persistent editable solid','Apply')
    _,first=s.save_scene('source_multiloop',1)
    d=first[0]['parametric_definition'];r.w.require(d['type']=='constrained-multi-loop-extrusion-v1' and len(d['loops'])==3,'Persistent loop recipe missing')
    s.select(first[0]);s.menu('Create',"Associative extrusion from selected body's sketch...")
    s.accept('Linked sketch extrusion — parameters',[4,15]);_,before=s.save_scene('source_and_link',2)
    r.w.require(before[1]['linked_sketch_extrusion']['source']==before[0]['id'],'Linked source missing')
    def open_editor():
        s.select(before[0]);s.menu('Create','Edit multi-loop sketch...');s.msg('Manage cutout loops','Add or remove','No');return s.dialog('Edit outer profile and shared datum')
    def set_depth(d,value):
        fields=[c for c in s.controls(d) if c.element_info.control_type=='Spinner' and c.is_visible() and c.is_enabled()]
        r.w.require(fields,'No depth editor');fields.sort(key=lambda c:c.rectangle().top)
        r.w.require(len(fields)==1 or fields[-1].rectangle().top>fields[-2].rectangle().bottom,'Depth editor not uniquely bottom-most')
        s.set_value(fields[-1],value)
    d=open_editor();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancelled_edit',2);r.unchanged(before,cancelled)
    def review():
        d=open_editor();set_depth(d,12);s.close_dialog(d,'Create / Update extrusion')
        for i in (1,2):s.close_dialog(s.dialog(f'Edit cutout {i} of 2 — shared datum and depth'),'Create / Update extrusion')
        s.msg('Coordinated engineering review','Resolve changed','No');return s.dialog('Review multi-loop history')
    d=review();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancelled_preview',2);r.unchanged(before,cancelled)
    d=review();s.close_dialog(d,'Apply');path,after=s.save_scene('edited',2)
    r.w.require(after[0]['id']==before[0]['id'] and after[1]['id']==before[1]['id'],'Stable identities lost')
    r.w.require(all(a['geometry_token']!=b['geometry_token'] for a,b in zip(after,before)),'Expected both source and descendant rebuilt')
    r.w.require(after[0]['parametric_definition']['depth_mm']==12 and after[0]['parametric_definition']['loops']==before[0]['parametric_definition']['loops'],'Loop history lost')
    loaded=r.undo_reopen(s,before,after,path);r.w.require(loaded[0]['parametric_definition']==after[0]['parametric_definition'],'Recipe lost on reopen')

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters,'A2_atomic_sketch_batch':batch,'A2_explicit_profile_rebind':rebind,'A2_multiloop_cancel':cancel_multiloop,'A3_editable_multiloop_history':editable_history}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega A passes 1–3 candidate UI acceptance; S65 legacy gate schema retained',runner_path=Path(__file__)))
