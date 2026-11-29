#!/usr/bin/env python3
"""Candidate native UI acceptance. Plan mode does not exercise the application."""
from pathlib import Path
import run_delta65 as r
from run_mega_a_pass3 import editable_history, face_boundary, tracked_parameters, batch, rebind, cancel_multiloop

def reviewed_pattern(s):
    s.box((10,10,10));_,base=s.save_scene('pattern_box',1)
    s.select(base[0]);s.menu('Assembly','Make selected body a component...');s.accept('Make component')
    _,before=s.save_scene('pattern_source',1)
    def review():
        s.select(before[0]);s.menu('Assembly','Create / refresh reviewed linear component pattern...')
        s.accept('Reviewed linear pattern',[3]);s.accept('Reviewed pattern spacing',[30,0,0])
        return s.dialog('Review linear component pattern')
    d=review();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('cancel_pattern',1);r.unchanged(before,cancelled)
    d=review();s.close_dialog(d,'Apply');path,after=s.save_scene('pattern_created',3)
    for i,p in enumerate(after[1:],1):
        witness=p['component_pattern_71'];r.w.require(witness['source']==before[0]['id'] and witness['index']==i and witness['count']==3,'Pattern receipt mismatch')
    r.undo_reopen(s,before,after,path)

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters,'A2_atomic_sketch_batch':batch,'A2_explicit_profile_rebind':rebind,'A2_multiloop_cancel':cancel_multiloop,'A3_editable_multiloop_history':editable_history,'A4_reviewed_linear_pattern':reviewed_pattern}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega A passes 1–4 candidate UI acceptance',runner_path=Path(__file__)))
