#!/usr/bin/env python3
"""D90 live Windows acceptance. Plan-only is not acceptance; all 53 C83 cases retained."""
import json,math,sys
from pathlib import Path
import run_mega_c83 as c
from fixtures_d90 import validate
r=c.r;w=c.w
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'/'mega_c83_hf1_verified_retry'))
import retry_c83_hf1 as hf1
from verify_native_job88 import audit

PROTECTED='d12ead8ad52eaf1b76a51c8852493134392e5e2cd08161cff7920d387597882b'
def gate(path,source):
    data,exe=c.gate(path,source)
    w.require(data.get('megaDIntegration')==90 and data['executableSha256']!=PROTECTED,'Fresh D90 native gate required, not protected C83')
    validate(path.parent/'d90_ui_fixtures',path.parent/'d90_fixture_index.json',data['d90FixtureIndexSha256'])
    return data,exe

def open_job(s):
    s.menu('Inspect','Review and replay manufacturing job...');d=s.dialog('Manufacturing job — ordered stock replay')
    w.require(not s.button_obj(d,'Save reviewed job bundle...').is_enabled(),'Unreviewed export enabled');return d

def set_json(s,d,aid,obj):
    # Exercise the native worksheet import path; do not touch the user's clipboard.
    path=s.folder/('worksheet_'+str(len(s.evidence))+'.json');path.write_text(json.dumps(obj,indent=2),encoding='utf-8')
    s.button(d,'Load worksheet JSON...');s.file('Open measurement worksheet',path,parent=d)
    w.wait_for(lambda:read_json(s,d,aid)==obj,'JSON editor readback',15);s.record_text('json_input_'+str(len(s.evidence)),json.dumps(obj))

def read_json(s,d,aid):
    e=s.control(d,aid=aid,types={'Edit','Document'})
    for v in r.old.values(e):
        try:
            result=json.loads(v)
            if isinstance(result,dict):return result
        except (ValueError,TypeError):pass
    raise w.Blocked('Could not read actual JSON editor '+aid)

def save_bundle(s,d,ids,remaining):
    s.button(d,'Review and replay');w.wait_for(lambda:s.button_obj(d,'Save reviewed job bundle...').is_enabled(),'successful actual stock replay',180)
    s.report(d,'remaining_mm3');s.button(d,'Save reviewed job bundle...');r.folder_picker(s,'Choose parent directory for new job bundle',s.folder,parent=d)
    s.accept('New job bundle',['review_bundle'],parent=d);folder=s.folder/'review_bundle';w.wait_for(lambda:(folder/'receipt.json').is_file(),'native job bundle',120)
    result=audit(folder);job=r.read(folder/'job.json');receipt=r.read(folder/'receipt.json');w.require([x['id'] for x in job['operations']]==ids,'Wrong machining stages');w.require(math.isclose(result['remaining_mm3'],remaining,abs_tol=.002),'Stock volume outside acceptance tolerance');w.require(all(x['removed_mm3']>0 for x in receipt['operations']),'Noncutting stage');s.record_text('bundle_independent_consistency',json.dumps(result));s.close_dialog(d)
    s.reopen(folder/'stock_stages.cadscene');_,parts=s.save_scene('stock_reopened',len(ids)+1);r.unchanged(r.read(folder/'stock_stages.cadscene')['parts'],parts)

def default_job(s):
    d=open_job(s);spec=read_json(s,d,'D85JobEditor');w.require(len(spec['operations'])==2,'Missing original default job');save_bundle(s,d,['first_slot','second_slot'],19406.902664)

def pocket(s,rect=False,finish=False):
    d=open_job(s);prior=read_json(s,d,'D85JobEditor')
    # Cancellation must not replace authored operations.
    s.button(d,'Create pocket job...');form=s.dialog('Prepare nominal pocket job',parent=d);s.close_dialog(form,'Cancel');w.require(read_json(s,d,'D85JobEditor')==prior,'Cancelled profile changed job')
    s.button(d,'Create pocket job...');form=s.dialog('Prepare nominal pocket job',parent=d)
    combo=s.control(form,'Pocket profile',aid='D90PocketProfile',types={'ComboBox'});combo.set_focus();s.keyboard.send_keys('{HOME}'+('{DOWN}' if rect else ''))
    expected='Tool-rounded rectangular' if rect else 'Circular';w.wait_for(lambda:any(x.strip()==expected for x in r.old.values(combo)),'pocket profile selection readback',8)
    if finish:
        # Last spinner is inside scroll area; keyboard focus scrolls it into view.
        candidates=[x for x in s.controls(form) if x.is_enabled() and x.element_info.control_type=='Spinner' and x.element_info.name=='Radial finishing allowance (0 = single operation)']
        w.require(len(candidates)==1,'Finishing allowance spinner missing');s.set_value(candidates[0],1)
    s.close_dialog(form,'OK');s.msg('Replace job editor?','operations','Yes');spec=read_json(s,d,'D85JobEditor')
    if rect:
        ids=['rectangular_pocket'];remaining=20000-2*(240-(4-math.pi)*9)
    elif finish:
        ids=[x['id'] for x in spec['operations']];w.require(len(ids)==2 and 'rough' in ids[0] and 'finish' in ids[1],'Rough/finish ordering missing');remaining=19378.463160318
    else:ids=['circular_pocket'];remaining=19378.463160318
    save_bundle(s,d,ids,remaining)

def inspection(s):
    path=s.exe.parent.parent/'verification'/'d90_ui_fixtures'/'inspection.cadscene';s.reopen(path);_,before=s.save_scene('drawing_source',1);s.select(before[0]);s.menu('File','Inspect measured part against saved drawing...');d=s.dialog('Revision-pinned dimensional inspection');spec=read_json(s,d,'D86WorksheetJson');w.require(len(spec['measurements'])==1,'Drawing fixture measurement inventory')
    s.button(d,'Evaluate measurements');s.msg('Dimensional inspection','numeric measured value');w.require(not s.button_obj(d,'Save reviewed result JSON...').is_enabled(),'Incomplete worksheet export enabled')
    nominal=spec['snapshot']['dimensions'][0]['nominal_mm'];spec['measurements'][0].update(measured_mm=nominal,uncertainty_mm=0.0)
    bad=json.loads(json.dumps(spec));bad['snapshot']['revision']='tampered';set_json(s,d,'D86WorksheetJson',bad);s.button(d,'Evaluate measurements');s.msg('Dimensional inspection','snapshot differs');w.require(not s.button_obj(d,'Save reviewed result JSON...').is_enabled(),'Stale worksheet export enabled')
    set_json(s,d,'D86WorksheetJson',spec);s.button(d,'Evaluate measurements');w.wait_for(lambda:s.button_obj(d,'Save reviewed result JSON...').is_enabled(),'inspection report ready',30);out=s.export(d,'Save reviewed result JSON...','Save reviewed dimensional inspection','inspection.json');report=r.read(out);w.require(report['review']==1 and not report['formal_approval'] and report['worksheet']==spec and len(report['worksheet_sha256'])==64,'Wrong guard-band report');s.close_dialog(d);_,after=s.save_scene('drawing_unchanged',1);r.unchanged(before,after)

def invalid_selection(s):
    s.box();_,before=s.save_scene('source',1);s.body_mode()
    s.menu('Inspect','Review nominal three-plane datum frame...');s.msg('Nominal datum frame','Select three distinct planar faces')
    s.menu('Assembly','Review planar component placement (U, V, rotation)...');s.msg('Planar component placement','Select two current coplanar faces')
    _,after=s.save_scene('unchanged',1);r.unchanged(before,after)

def datum(s):
    from pywinauto import mouse
    import time
    s.box((40,30,20));_,before=s.save_scene('datum_source',1);s.menu('Select','Faces (inspection)')
    for i,view in enumerate(('Top','Right','Front')):
        s.menu('View',view);s.menu('View','Fit all');vp=s.control(s.main,aid='CadViewport');rect=vp.rectangle();xy=(rect.width()//2,rect.height()//2)
        mouse.move(coords=(rect.left+xy[0],rect.top+xy[1]));time.sleep(.3);vp.click_input(coords=xy,key_down='control' if i else '');s.capture('datum_face_'+str(i))
    s.menu('Inspect','Review nominal three-plane datum frame...');s.choice('Nominal datum frame',0);s.choice('Nominal datum frame',0);d=s.dialog('Nominal three-plane datum frame');out=s.export(d,'Save datum reference JSON...','Save nominal datum frame','datum.json');data=r.read(out)
    w.require(data['body_id']==before[0]['id'] and data['geometry_token']==before[0]['geometry_token'] and len({x['face_index'] for x in data['ordered_planes_primary_secondary_tertiary']})==3 and data['intersection_residual_mm']<1e-6 and not data['formal_approval'],'Invalid datum witness or result')
    x,y,z=[data[k] for k in ('x_axis','y_axis','z_axis')];cross=[x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]];w.require(all(abs(a-b)<1e-7 for a,b in zip(cross,z)),'Datum not right handed');s.close_dialog(d);s.body_mode();_,after=s.save_scene('datum_unchanged',1);r.unchanged(before,after)

def planar(s):
    from pywinauto import mouse
    import time
    fixture=s.exe.parent.parent/'verification'/'d90_ui_fixtures'/'planar_pair.cadscene';s.reopen(fixture);_,before=s.save_scene('planar_source',3);fixed,moving,hidden=before
    def select_faces():
        # Two equally sized boxes span 30 mm in top view, hidden fixture omitted
        # from Fit All. Use actual visible viewport, not indexed API selection.
        s.body_mode();vp=r.viewport(s,'Top','Faces (inspection)');rect=vp.rectangle()
        # Fit All uses 12% margin; the two centres are +/- 10 mm from view centre.
        span=min(rect.width(),rect.height()*3)*.76
        for i,sign in enumerate((-1,1)):
            xy=(round(rect.width()/2+sign*span/3),rect.height()//2);mouse.move(coords=(rect.left+xy[0],rect.top+xy[1]));time.sleep(.3);vp.click_input(coords=xy,key_down='control' if i else '');s.capture('planar_face_'+str(len(s.evidence)))
    def review(u):
        select_faces();s.menu('Assembly','Review planar component placement (U, V, rotation)...');d=s.dialog('Planar component placement');combos=r.old.unique([x for x in s.controls(d) if x.is_visible() and x.is_enabled() and x.element_info.control_type=='ComboBox']);w.require(len(combos)==1,'Expected one fixed-body selector');combo=combos[0];combo.set_focus();s.keyboard.send_keys('{HOME}');
        if not any(fixed['id'] in v for v in r.old.values(combo)):s.keyboard.send_keys('{DOWN}')
        w.wait_for(lambda:any(fixed['id'] in v for v in r.old.values(combo)),'explicit fixed body identity',10);s.close_dialog(d,'OK');s.accept('Relative planar displacement',[u,0,0,1,0,0])
    review(40);s.msg('Planar component placement','nominal interference');s.body_mode();_,unchanged=s.save_scene('hidden_fixture_rejected',3);r.unchanged(before,unchanged)
    review(5);s.msg('Review planar component placement','Motion samples: 2','Cancel');s.body_mode();_,cancelled=s.save_scene('cancelled',3);r.unchanged(before,cancelled)
    review(5);s.msg('Review planar component placement','Motion samples: 2','Apply');s.body_mode();path,after=s.save_scene('placed',3);by_id={p['id']:p for p in after};r.unchanged([fixed,hidden],[by_id[fixed['id']],by_id[hidden['id']]]);w.require(by_id[moving['id']]['geometry_token']!=moving['geometry_token'],'Moving body unchanged');w.require(by_id[moving['id']]['occurrence_id']==moving['occurrence_id'],'Occurrence identity changed');r.undo_reopen(s,before,after,path)

NEW={'D90_ordered_job':default_job,'D90_circular_pocket':lambda s:pocket(s),'D90_rectangular_pocket':lambda s:pocket(s,rect=True),'D90_rough_finish':lambda s:pocket(s,finish=True),'D90_drawing_inspection':inspection,'D90_datum_planar_selection_guard':invalid_selection,'D90_nominal_datum':datum,'D90_planar_motion':planar}
CASES={**c.CASES,**NEW}
SMOKE=tuple(dict.fromkeys((*c.SMOKE,*NEW)))
def install():
    # Reuse the proven HF1 interaction methods, not its historical binary pin.
    # The fresh D90 gate below is mandatory and rejects C83 itself.
    hf1.install(c);r.CASES.update(NEW);r.SMOKE=SMOKE;r.gate=gate
    return r
if __name__=='__main__':
    install();raise SystemExit(r.main(scope='D90 A+B+C+D scoped live UI candidate; no industrial qualification',runner_path=Path(__file__)))
