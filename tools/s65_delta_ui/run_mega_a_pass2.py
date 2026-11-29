#!/usr/bin/env python3
"""Actual native UI acceptance for Mega A pass 2. Plan-only is not execution."""
from pathlib import Path
import run_delta65 as r
from run_mega66_69 import face_boundary,tracked_parameters

def batch(s):
    s.menu('Create','Constrained polygon from vertices...');s.accept('Constrained polygon from vertices');s.accept('Constrained polygon extrusion',[10]);_,before=s.save_scene('sketch',1)
    title='Batch sketch: '+before[0]['name']
    def open_batch():
        s.select(before[0]);s.menu('Edit','Review selected sketch batch...');return s.dialog(title)
    d=open_batch();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancelled_canvas',1);r.unchanged(before,cancelled)
    def reviewed():
        d=open_batch()
        # Depth is the bottom-most numeric editor in the existing protected canvas.
        fields=[c for c in s.controls(d) if c.element_info.control_type=='Spinner' and c.is_visible() and c.is_enabled()]
        r.w.require(fields,'No sketch numeric editors');fields.sort(key=lambda c:c.rectangle().top)
        r.w.require(len(fields)==1 or fields[-1].rectangle().top>fields[-2].rectangle().bottom,'Depth editor not uniquely below datum fields')
        s.set_value(fields[-1],15)
        s.close_dialog(d,'Create / Update extrusion');d=s.dialog('Review atomic sketch batch');s.report(d,'Changed bodies:');return d
    d=reviewed();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancelled_batch',1);r.unchanged(before,cancelled)
    d=reviewed();r.w.require(not s.button_obj(d,'Apply').is_enabled(),'Unacknowledged review enabled');s.control(d,name='I acknowledge every listed drawing, annotation and assembly impact.',types={'CheckBox'}).click_input();s.close_dialog(d,'Apply');path,after=s.save_scene('batch_edited',1)
    r.w.require(before[0]['id']==after[0]['id'] and before[0]['geometry_token']!=after[0]['geometry_token'],'Expected one rebuilt root with stable identity')
    r.undo_reopen(s,before,after,path)

def rebind(s):
    s.box();s.top_face();s.menu('Create','Extrude selected planar face as solid...');s.accept('Extrude selected planar face',[0,0,5]);d=s.dialog('Profile solid | result operation');s.control(d,aid='S61TrackProfile',types={'CheckBox'}).click_input();s.close_dialog(d,'OK');s.msg('Preview profile solid','volume 12000','Apply');s.body_mode();s.box((60,40,15));_,before=s.save_scene('two_sources',3)
    old=before[1]['profile_feature_61']['recipe']['sections'][0]
    def open_editor():
        s.select(before[1]);s.menu('Create','Replace tracked profile references...');return s.dialog('Replace tracked profile references')
    d=open_editor();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancelled_rebind',3);r.unchanged(before,cancelled)
    def choose(title,parent,index):
        d=s.dialog(title,parent=parent);combo=r.old.unique([c for c in s.controls(d) if c.element_info.control_type=='ComboBox' and c.is_visible() and c.is_enabled()]);r.w.require(len(combo)==1,'Expected single replacement selector');combo[0].set_focus();s.keyboard.send_keys('{HOME}'+'{DOWN}'*index);s.close_dialog(d,'OK')
    d=open_editor();s.button(d,'Choose exact replacement...');choose('Replacement source',d,1);choose('Exact topology replacement',d,old['index']-1);s.close_dialog(d,'OK');s.msg('Review exact reference replacements','Confirm this geometry','Apply');path,after=s.save_scene('rebound',3)
    ref=after[1]['profile_feature_61']['recipe']['sections'][0];r.w.require(ref['body']==before[2]['id'] and ref['token']==before[2]['geometry_token'],'Replacement source not persisted');r.w.require(after[1]['id']==before[1]['id'] and after[1]['geometry_token']!=before[1]['geometry_token'],'Expected result identity preserved and new revision');r.unchanged([before[0],before[2]],[after[0],after[2]]);r.undo_reopen(s,before,after,path)

def cancel_multiloop(s):
    s.box();_,before=s.save_scene('before_multiloop',1);s.menu('Create','Sketch multiple loops on canvas...');s.accept('Multi-loop canvas',[2]);d=s.dialog('Outer loop — set shared datum and depth');s.close_dialog(d,'Cancel');_,after=s.save_scene('cancelled_multiloop',1);r.unchanged(before,after)

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters,'A2_atomic_sketch_batch':batch,'A2_explicit_profile_rebind':rebind,'A2_multiloop_cancel':cancel_multiloop}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega A passes 1–2 candidate UI acceptance; S65 legacy gate schema retained',runner_path=Path(__file__)))
