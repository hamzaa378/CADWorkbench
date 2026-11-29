#!/usr/bin/env python3
"""Native UI delta for Mega A pass 1; existing 31-case inventory remains separate."""
from pathlib import Path
import re
import run_delta65 as r

def face_boundary(s):
    s.box();_,before=s.save_scene('source',1)
    def review(button):
        s.top_face();s.menu('Create','Fill selected face boundary...');d=s.dialog('Preview face boundary patch');text=s.report(d,'area ')
        m=re.search(r'area ([0-9.eE+-]+) mm',text);r.w.require(m and r.old.near(float(m.group(1)),2400,.001),'Face patch area must equal source area');s.close_dialog(d,button)
    review('Cancel');s.body_mode();_,cancelled=s.save_scene('cancelled',1);r.unchanged(before,cancelled)
    review('Apply');s.body_mode();path,after=s.save_scene('patch',2);r.unchanged(before,after[:1]);r.w.require(after[1].get('body_type')=='surface' and after[1]['name']=='Face Boundary Patch','Expected independent surface');r.undo_reopen(s,before,after,path)

def tracked_parameters(s):
    s.box();s.top_face();s.menu('Create','Extrude selected planar face as solid...');s.accept('Extrude selected planar face',[0,0,5]);d=s.dialog('Profile solid | result operation');s.control(d,aid='S61TrackProfile',types={'CheckBox'}).click_input();s.close_dialog(d,'OK');s.msg('Preview profile solid','volume 12000','Apply');s.body_mode();_,before=s.save_scene('tracked',2)
    r.w.require(before[1].get('profile_feature_61'),'Expected persistent profile definition')
    def edit(z=None,button='OK'):
        s.select(before[1]);s.menu('Create','Edit tracked profile parameters...');d=s.dialog('Tracked profile parameters')
        if z is not None:s.set_value(s.control(d,aid='S67Parameter2',types={'Edit'}),z)
        s.close_dialog(d,button)
    edit('nonnumeric');s.msg('Tracked profile parameters','Enter finite numeric parameters');_,invalid=s.save_scene('invalid',2);r.unchanged(before,invalid)
    edit(7,'Cancel');_,cancelled=s.save_scene('cancelled_dialog',2);r.unchanged(before,cancelled)
    edit(7);s.msg('Review tracked profile parameters','volume 16800','Cancel');_,cancelled=s.save_scene('cancelled_preview',2);r.unchanged(before,cancelled)
    edit();s.msg('Review tracked profile parameters','volume 12000','Apply');_,noop=s.save_scene('unchanged_recipe',2);r.unchanged(before,noop)
    edit(7);s.msg('Review tracked profile parameters','volume 16800','Apply');path,after=s.save_scene('edited',2);r.w.require(after[1]['id']==before[1]['id'] and after[1]['geometry_token']!=before[1]['geometry_token'] and after[1].get('profile_feature_61'),'Tracked identity/revision invalid');r.unchanged(before[:1],after[:1]);r.undo_reopen(s,before,after,path)

if __name__=='__main__':
    r.CASES={'M66_face_boundary':face_boundary,'M67_69_tracked_parameters':tracked_parameters}
    r.SMOKE=tuple(r.CASES)
    raise SystemExit(r.main(scope='Mega A pass 1 new UI acceptance only; S65 legacy gate schema retained',runner_path=Path(__file__)))
