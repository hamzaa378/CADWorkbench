#!/usr/bin/env python3
"""External UI-only retry overlay for the exact native-compiled MegaAB HF2.
No source/build changes; no replacement of the original native gate.
"""
import argparse, json, sys, time
from pathlib import Path
import hashlib

MANIFEST='1aa635b4c09d0bbe84b16699bb330fd1d75962c12ea872509607bce665197cc2'
EXE='1e67340ba52bda834281f5ab62100b3efc46a9aafb0f6aaf55db6b9021535bf8'
ORIGINAL_RUNNER='babc492441398763ca1a0e5e41b57c5d59f3dd575a57df289761eac3d63cec0f'
FOCUSED=('D52_configuration','D64_boundary_patch','AB77_indexed_boundary')
# Offset inward from the observed silhouette, with alternate points along each side.
# Zero offset remains the first attempt. All attempts use genuine viewport clicks.
PROFILES=((0,.5),(2,.5),(-2,.5),(1,.38),(-1,.62),(3,.62),(-3,.38))

def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def surface_label(part):
    if part.get('body_type')=='surface':return part['name']+' — Surface'
    if part.get('occurrence_id'):
        return (part.get('component_name') or part['name'])+' — occurrence '+part['occurrence_id'][:8]
    return part['name']

def edge_points(bounds,inset,fraction):
    a,c,b,d=bounds
    if b-a<40 or d-c<20 or abs(inset)>3 or not .25<=fraction<=.75:raise ValueError('Unsafe boundary click plan')
    x=round(a+(b-a)*fraction);y=round(c+(d-c)*fraction)
    return [(x,c+inset),(b-inset,y),(x,d-inset),(a+inset,y)]

def classify_boundary(text):
    if 'Create a detached positional-continuity surface patch' in text:return 'review'
    if ('Select 3–16 edges forming one closed boundary' in text or 'Selected edges must form one unambiguous closed loop' in text):return 'retry_selection'
    return 'reject' if any(t in text for t in ('stale','Cannot orient','Invalid patch edge','Duplicate patch edge','Missing patch endpoint','failed validity','Boundary patch failed','Edges must form','Cannot build','failed')) else None

def validate_pins(data,source,exe):
    if data.get('sourceManifestSha256')!=MANIFEST or data.get('executableSha256')!=EXE:raise ValueError('Not the pinned HF2 native run')
    if sha(source/'SHA256SUMS.txt')!=MANIFEST or sha(source/'tools/s65_delta_ui/run_ab_final77.py')!=ORIGINAL_RUNNER or sha(exe)!=EXE:raise ValueError('HF2 source, runner or executable hash mismatch')

def main():
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('--source',type=Path,required=True);ap.add_argument('--gate',type=Path);ap.add_argument('--output',type=Path);ap.add_argument('--allow-active-desktop',action='store_true');ap.add_argument('--plan-only',action='store_true');a=ap.parse_args()
    source=a.source.resolve()
    if sha(source/'SHA256SUMS.txt')!=MANIFEST or sha(source/'tools/s65_delta_ui/run_ab_final77.py')!=ORIGINAL_RUNNER:ap.error('Expected unchanged HF2 source')
    sys.path.insert(0,str(source/'tools/s65_delta_ui'))
    import run_ab_final77 as original
    r=original.r;w=r.w;old=r.old
    from owner_window import owned_match
    base_session=r.Session
    class RetrySession(base_session):
        def select(self,p):
            # Exact label is the actual C++ Design browser contract. No prefix or
            # generic tree-item fallback, and the normal occurrence path is retained.
            if p.get('body_type')!='surface':return super().select(p)
            tree=self.control(self.main,'Design bodies tree',aid='S41ModelTree',types={'Tree','DataGrid','Table'})
            label=surface_label(p);row=self.control(tree,label,types={'TreeItem','DataItem'},prefix=False)
            self.record_text('surface_selection_'+str(len(self.evidence)),label)
            row.click_input()
        def save_scene(self,name,count,movable=None,receipt=None):
            if self.folder.name!='D52_configuration' or name!='base':return super().save_scene(name,count,movable,receipt)
            # First save of the newly created untitled project. Wait until the
            # create modal is gone AND the main title shows the dirty new scene.
            h=self.hwnd(self.main)
            def idle_dirty():
                rows=w.native_windows(self.proc.pid)
                return len(rows)==1 and rows[0]['handle']==h and 'untitled' in w.normalize(rows[0]['title']) and rows[0]['title'].rstrip().endswith('*')
            w.wait_for(idle_dirty,'untitled dirty scene with no owned dialogs',20)
            p=self.folder/'base.cadscene';w.require(not p.exists(),'Refusing to overwrite evidence scene')
            self.main.set_focus();self.keyboard.send_keys('^s')
            self.log_windows('HF3 first save Ctrl+S')
            def dialog_or_other():
                rows=w.native_windows(self.proc.pid)
                target=owned_match(rows,'Save project',h,native_file=True)
                if target:return target
                if any(x['handle']!=h and x.get('owner') for x in rows):raise w.Blocked('Unexpected owned window during first save')
                return None
            try:w.wait_for(dialog_or_other,'HF3 first-save owned native dialog',8)
            except w.Blocked as exc:
                # Never issue a second save while any modal exists, nor retry
                # an ambiguous owner/class match.
                if not str(exc).startswith('UI control/state not observable:') or not idle_dirty():raise
                self.record_text('first_save_fallback','Ctrl+S did not open a modal; retry exact File > Save As once')
                self.menu('File','Save As...')
            self.file_dialog('Save project',p,'Save')
            w.wait_for(lambda:p.is_file() and p.stat().st_size>0,'saved CAD scene',90)
            parts=w.scene(p,count,movable,receipt);self.evidence.append(p.name);self.capture('base_viewport');return p,parts
    def boundary(s):
        from pywinauto import mouse
        # Preserve the original box/edge-extrusion fixture and all its assertions.
        s.box();_,orig=s.save_scene('box_source',1)
        vp=r.viewport(s,'Top','Edges (inspection)');a,c,b,d=r.rectangle_bounds(vp)
        vp.click_input(coords=((a+b)//2,c));s.menu('Create','Extrude selected edge as a surface...');s.accept('Extrude selected edge as a surface',[0,40,0])
        s.body_mode();_,fixture=s.save_scene('surface_fixture',2)
        w.require(fixture[1].get('body_type')=='surface' and fixture[0]['geometry_token']==orig[0]['geometry_token'],'Single-face fixture creation failed or box geometry changed')
        s.select(fixture[0]);s.menu('View','Hide selected bodies');_,before=s.save_scene('source',2)
        w.require(not before[0]['visible'] and before[1]['visible'],'Expected only planar fixture visible');r.unchanged(fixture,before)
        for attempt,(inset,fraction) in enumerate(PROFILES,1):
            # Toggling modes explicitly clears the previous XOR selection.
            s.body_mode();vp=r.viewport(s,'Top','Edges (inspection)');time.sleep(.35)
            bounds=r.rectangle_bounds(vp);pts=edge_points(bounds,inset,fraction)
            vp.count=attempt*10
            s.record_text(f'boundary_attempt_{attempt}',json.dumps({'bounds':bounds,'inset':inset,'fraction':fraction,'points':pts}))
            rect=vp.rectangle()
            for i,(x,y) in enumerate(pts):
                # Allow OCCT hover detection to settle before the real click.
                mouse.move(coords=(rect.left+x,rect.top+y));time.sleep(.25)
                vp.click_input(coords=(x,y),key_down='control' if i else '')
            s.capture(f'selected_boundary_{attempt}');s.menu('Create','Fill selected edge boundary...');dialog=s.dialog('Boundary patch',timeout=90)
            def outcome():
                text='\n'.join(dict.fromkeys(v for ctl in s.controls(dialog) if ctl.is_visible() and ctl.element_info.control_type in ('Text','Edit','Document') for v in old.values(ctl)))
                status=classify_boundary(text)
                if status:return status,text
            status,text=w.wait_for(outcome,'boundary review or rejection',20)
            s.record_text(f'boundary_outcome_{attempt}',text);s.capture(f'boundary_dialog_{attempt}',dialog)
            if status=='review':
                s.close_dialog(dialog,'Yes');break
            if status!='retry_selection':raise w.Blocked('Non-selection boundary failure: '+text)
            s.close_dialog(dialog,'OK')
            _,unchanged=s.save_scene(f'rejected_selection_{attempt}',2);r.unchanged(before,unchanged)
            w.require(not unchanged[0]['visible'] and unchanged[1]['visible'],'Rejected selection changed source visibility')
        else:raise w.Blocked('All seven genuine viewport selection plans rejected; inspect boundary_outcome_N evidence. No indexed/face fallback counted.')
        s.body_mode();path,after=s.save_scene('patch',3)
        w.require(after[2].get('body_type')=='surface' and after[2]['name']=='Boundary Patch','Expected detached surface')
        r.unchanged(before,after[:2]);w.require(not after[0]['visible'] and after[1]['visible'],'Source visibility changed')
        loaded=r.undo_reopen(s,before,after,path);w.require(loaded[2].get('body_type')=='surface' and not loaded[0]['visible'] and loaded[1]['visible'],'Surface type or fixture visibility lost on reopen')
    def gate(path,root):
        data,exe=original.gate(path,root);validate_pins(data,root,exe);return data,exe
    r.Session=RetrySession;r.CASES={**original.BASE,**original.INHERITED,**original.NEW};r.CASES['D64_boundary_patch']=boundary;r.gate=gate
    if a.plan_only:
        print(json.dumps({'native_ui_run':False,'selected':list(FOCUSED),'planned_inventory':list(r.CASES),'sourceManifestSha256':MANIFEST},indent=2));return 0
    if not a.gate or not a.output or not a.allow_active_desktop:ap.error('Need gate, new output, active desktop consent')
    sys.argv=[sys.argv[0],'--source',str(source),'--gate',str(a.gate.resolve()),'--output',str(a.output.resolve()),'--allow-active-desktop','--only',*FOCUSED]
    return r.main(scope='HF3 external UI-only focused retry; original HF2 native source and executable pinned',runner_path=Path(__file__).resolve())
if __name__=='__main__':raise SystemExit(main())
