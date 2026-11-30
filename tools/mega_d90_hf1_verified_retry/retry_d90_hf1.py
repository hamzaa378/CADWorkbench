#!/usr/bin/env python3
"""UI-only focused retry, pinned to the original D90 source and native gate."""
import argparse, hashlib, json, math, sys, time
from pathlib import Path
MANIFEST='1228d8ba2e2cc50974c52a82cc8d5e751d78cd9e410986a36984134cebfd5b22'
EXE='0afebb9c17f78f2fdabf76689214d305d60ed82b3505c7a2100134d29eca661c'
RUNNER='284e55c7ae1760b7d2d53546f9e1f78d51b6965086648b029f5880767a0667c8'
BASE='af807734107bd6fad29a689af7a928840e8594e1c2fd77643ebf94d5826046c8'
TARGETS=('D90_rectangular_pocket','D90_nominal_datum')
FIELDS={'Pocket radius (circular)':False,'Pocket half X (rectangular)':True,'Pocket half Y (rectangular)':True}
WARNING='Select three distinct planar faces of one solid in face selection mode.'
PROFILES=(('Top','Right','Front'),('Front','Top','Right'),('Right','Front','Top'))

def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def load(source):
    source=source.resolve();p=source/'tools/s65_delta_ui/run_mega_d90.py'
    if sha(source/'SHA256SUMS.txt')!=MANIFEST or sha(p)!=RUNNER:raise ValueError('Wrong D90 source or original runner')
    sys.path.insert(0,str(p.parent));import run_mega_d90 as d
    if Path(d.__file__).resolve()!=p:raise ValueError('Wrong source import')
    return d

def rectangular_state(rows):
    out={}
    for name,enabled in rows:
        if name not in FIELDS:continue
        if name in out:return None
        out[name]=bool(enabled)
    return out if out==FIELDS else None

def click_point(bounds,i,attempt):
    a,c,b,d=bounds
    if b-a<40 or d-c<20:raise ValueError('Unsafe face bounds')
    x,y=((.43,.46),(.55,.53),(.48,.57))[(i+attempt)%3]
    return round(a+(b-a)*x),round(c+(d-c)*y)

def classify_datum(text,selectors):
    if WARNING in text and selectors==0:return 'retry_selection'
    if 'Primary plane A' in text and selectors==1:return 'primary'
    return 'unexpected'

def install(d):
    r=d.install();w=d.w;old=r.old
    def rectangle(s):
        from pywinauto import mouse
        editor=d.open_job(s);prior=d.read_json(s,editor,'D85JobEditor')
        s.button(editor,'Create pocket job...');form=s.dialog('Prepare nominal pocket job',parent=editor);s.close_dialog(form,'Cancel');w.require(d.read_json(s,editor,'D85JobEditor')==prior,'Cancelled profile changed job')
        s.button(editor,'Create pocket job...');form=s.dialog('Prepare nominal pocket job',parent=editor)
        def state():
            return rectangular_state([(x.element_info.name,x.is_enabled()) for x in s.controls(form) if x.element_info.control_type=='Spinner'])
        def item():
            rows=old.unique([x for win in s.windows() for x in s.controls(win) if x.is_visible() and x.is_enabled() and x.element_info.control_type in ('ListItem','DataItem','MenuItem') and x.element_info.name=='Tool-rounded rectangular'])
            if len(rows)>1:raise w.Blocked('Ambiguous rectangular profile popup')
            return rows[0] if rows else None
        for attempt in range(3):
            if state():break
            combo=s.control(form,'Pocket profile',aid='D90PocketProfile',types={'ComboBox'});rr=combo.rectangle()
            # Physically open the exact dropdown, rather than assuming UIA focus was applied.
            mouse.click(coords=(rr.right-min(12,rr.width()//4),rr.top+rr.height()//2));time.sleep(.35)
            try:option=w.wait_for(item,'exact rectangular popup option',3)
            except w.Blocked as e:
                if not str(e).startswith('UI control/state not observable:'):raise
                # Qt may not expose popup items; Escape closes only the popup if open.
                # Do not send Enter to the form or dispatch the modelling command.
                rows=w.native_windows(s.proc.pid);h=s.hwnd(form)
                popups=[x for x in rows if x['handle'] not in (h,s.hwnd(editor),s.hwnd(s.main)) and not x['title'] and x['owner']==h and x['class'].startswith('Qt')]
                if len(popups)==1:
                    s.keyboard.send_keys('{END}{ENTER}');time.sleep(.35)
                else:
                    # Closed combo: actual click plus End, never Enter.
                    combo.click_input();s.keyboard.send_keys('{END}');time.sleep(.35)
                    # If this opened a popup with uncommitted selection, exact option is required.
                    option=item()
                    if option is not None:option.click_input()
            else:option.click_input()
            try:w.wait_for(state,'rectangular half-X/half-Y enabled and circle radius disabled',5);break
            except w.Blocked as e:
                if not str(e).startswith('UI control/state not observable:'):raise
                s.capture('profile_retry_'+str(attempt),form)
        result=state();w.require(result==FIELDS,'Rectangular profile was not selected; no job submitted')
        s.record_text('rectangular_profile_readback',json.dumps(result));s.capture('rectangular_profile_verified',form)
        s.close_dialog(form,'OK');s.msg('Replace job editor?','operations','Yes');spec=d.read_json(s,editor,'D85JobEditor')
        w.require([x['id'] for x in spec['operations']]==['rectangular_pocket'],'Wrong generated rectangular job')
        d.save_bundle(s,editor,['rectangular_pocket'],20000-2*(240-(4-math.pi)*9))
    def datum(s):
        from pywinauto import mouse
        import ctypes
        u=ctypes.windll.user32;vk=0x11
        s.box((40,30,20));_,before=s.save_scene('datum_source',1)
        for attempt,views in enumerate(PROFILES):
            s.body_mode();s.menu('Select','Faces (inspection)')
            for i,view in enumerate(views):
                s.menu('View',view);s.menu('View','Fit all');vp=s.control(s.main,aid='CadViewport');rect=vp.rectangle();xy=click_point(r.rectangle_bounds(vp),i,attempt)
                mouse.move(coords=(rect.left+xy[0],rect.top+xy[1]));time.sleep(.35)
                r.hf1.click_selected(rect,xy,i>0,lambda p:mouse.click(button='left',coords=p),lambda:bool(u.GetAsyncKeyState(vk)&0x8000),lambda down:u.keybd_event(vk,0,0 if down else 2,0),time.sleep)
                s.record_text('datum_click_'+str(attempt)+'_'+str(i),json.dumps({'view':view,'coords':xy,'ctrl':i>0}));s.capture('datum_face_'+str(attempt)+'_'+str(i))
            s.menu('Inspect','Review nominal three-plane datum frame...');dialog=s.dialog('Nominal datum frame',timeout=30)
            text='\n'.join(v for x in s.controls(dialog) if x.is_visible() and x.element_info.control_type=='Text' for v in old.values(x))
            combos=old.unique([x for x in s.controls(dialog) if x.is_visible() and x.is_enabled() and x.element_info.control_type=='ComboBox'])
            outcome=classify_datum(text,len(combos));s.record_text('datum_outcome_'+str(attempt),text);s.capture('datum_outcome_'+str(attempt),dialog)
            if outcome=='retry_selection':
                s.close_dialog(dialog,'OK');continue
            if outcome!='primary':raise w.Blocked('Unexpected datum dialog; no retry: '+text)
            break
        else:raise w.Blocked('Three distinct face selection not achieved after three attempts')
        s.choice('Nominal datum frame',0);s.choice('Nominal datum frame',0);review=s.dialog('Nominal three-plane datum frame');out=s.export(review,'Save datum reference JSON...','Save nominal datum frame','datum.json');data=r.read(out)
        w.require(data['body_id']==before[0]['id'] and data['geometry_token']==before[0]['geometry_token'] and len({x['face_index'] for x in data['ordered_planes_primary_secondary_tertiary']})==3 and data['intersection_residual_mm']<1e-6 and not data['formal_approval'],'Invalid datum witness or result')
        x,y,z=[data[k] for k in ('x_axis','y_axis','z_axis')];cross=[x[1]*y[2]-x[2]*y[1],x[2]*y[0]-x[0]*y[2],x[0]*y[1]-x[1]*y[0]];w.require(all(abs(a-b)<1e-7 for a,b in zip(cross,z)),'Datum not right handed');s.close_dialog(review);s.body_mode();_,after=s.save_scene('datum_unchanged',1);r.unchanged(before,after)
    r.CASES.update(dict(zip(TARGETS,(rectangle,datum))))
    def gate(path,source):
        data,exe=d.gate(path,source);w.require(data['sourceManifestSha256']==MANIFEST and data['executableSha256']==EXE,'Exact original D90 executable required');return data,exe
    r.gate=gate
    return r

def main():
    ap=argparse.ArgumentParser(add_help=False);ap.add_argument('--source',type=Path,required=True);ap.add_argument('--only',nargs='+',required=True);a,_=ap.parse_known_args()
    if tuple(a.only)!=TARGETS:ap.error('Retry exactly the two original blocked scenarios')
    r=install(load(a.source));return r.main(scope='D90 HF1 focused UI retry; original source and executable unchanged',runner_path=Path(__file__))
if __name__=='__main__':raise SystemExit(main())
