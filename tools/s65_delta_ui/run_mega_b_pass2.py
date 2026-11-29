#!/usr/bin/env python3
"""Candidate native UI workflows; plan mode does not execute Qt."""
from pathlib import Path
import run_delta65 as r
from run_mega_b_pass1 import circular_resize, reviewed_pattern, editable_history, face_boundary, tracked_parameters, batch, rebind, cancel_multiloop

def tilted_pattern(s):
    s.box((10,10,10));_,base=s.save_scene('tilt_box',1)
    s.select(base[0]);s.menu('Assembly','Make selected body a component...');s.accept('Make component')
    _,before=s.save_scene('tilt_source',1)
    def review():
        s.select(before[0]);s.menu('Assembly','Edit reviewed component pattern (linear / circular / count)...')
        s.choice('Reviewed pattern',2);s.accept('Reviewed pattern',[4]);s.accept('Reviewed arbitrary-axis pattern',[0,-50,0,90,1,0,0]);return s.dialog('Review component pattern')
    d=review();s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('tilt_cancelled',1);r.unchanged(before,cancelled)
    d=review();s.close_dialog(d,'Apply');path,after=s.save_scene('tilt_created',4)
    for p in after[1:]:
        r.w.require(p['component_pattern_71']['circular_axis']==[0,-50,0,90,1,0,0],'Tilted receipt missing')
    r.undo_reopen(s,before,after,path)

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters,'A2_atomic_sketch_batch':batch,'A2_explicit_profile_rebind':rebind,'A2_multiloop_cancel':cancel_multiloop,'A3_editable_multiloop_history':editable_history,'A4_reviewed_linear_pattern':reviewed_pattern,'B1_circular_resize':circular_resize,'B2_tilted_pattern':tilted_pattern}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega B Pass 2 candidate UI acceptance',runner_path=Path(__file__)))
