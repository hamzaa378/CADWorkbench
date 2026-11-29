#!/usr/bin/env python3
"""Candidate Windows UI tests; plan mode is not GUI acceptance."""
from pathlib import Path
import run_delta65 as r
from run_mega_a_pass4 import reviewed_pattern, editable_history, face_boundary, tracked_parameters, batch, rebind, cancel_multiloop

def circular_resize(s):
    s.box((10,10,10));_,base=s.save_scene('circle_box',1)
    s.select(base[0]);s.menu('Assembly','Make selected body a component...');s.accept('Make component')
    _,before=s.save_scene('circle_source',1)
    def review(count,step):
        s.select(before[0]);s.menu('Assembly','Edit reviewed component pattern (linear / circular / count)...')
        s.choice('Reviewed pattern',1);s.accept('Reviewed pattern',[count]);s.accept('Reviewed circular pattern',[-40,-40,0,step]);return s.dialog('Review component pattern')
    d=review(3,90);s.close_dialog(d,'Cancel');_,cancelled=s.save_scene('circle_cancelled',1);r.unchanged(before,cancelled)
    d=review(3,90);s.close_dialog(d,'Apply');_,three=s.save_scene('circle_three',3)
    ids={p['id'] for p in three};r.w.require(all(p['component_pattern_71']['circular_z']==[-40,-40,0,90] for p in three[1:]),'Missing circular receipt')
    d=review(4,90);s.close_dialog(d,'Apply');_,four=s.save_scene('circle_four',4);r.w.require(ids.issubset({p['id'] for p in four}),'Growth lost IDs')
    d=review(3,90);s.close_dialog(d,'Apply');path,after=s.save_scene('circle_shrink',3);r.w.require(ids=={p['id'] for p in after},'Shrink lost retained IDs')
    r.undo_reopen(s,four,after,path)

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters,'A2_atomic_sketch_batch':batch,'A2_explicit_profile_rebind':rebind,'A2_multiloop_cancel':cancel_multiloop,'A3_editable_multiloop_history':editable_history,'A4_reviewed_linear_pattern':reviewed_pattern,'B1_circular_resize':circular_resize}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega B Pass 1 candidate UI acceptance',runner_path=Path(__file__)))
