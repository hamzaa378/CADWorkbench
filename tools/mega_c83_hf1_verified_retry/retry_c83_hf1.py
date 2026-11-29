#!/usr/bin/env python3
"""External C83 UI-only recovery. Original source and native gate stay untouched."""
import argparse, hashlib, json, sys, time
from pathlib import Path
MANIFEST='498d59117269360a8b4fb7333724d01f7ec67ca8686174996f92af0a4ebd875a'
EXE='d12ead8ad52eaf1b76a51c8852493134392e5e2cd08161cff7920d387597882b'
ORIGINAL_RUNNER='67a96ad7c7d641b845504703873eff5bac1452c9b353952c166f77a879d8e5a7'
BASELINE='7902c60f0743551f6ef6a7bbd22cf4e41330024a8f33ea8e8b2c96e8d402399d'
TARGETS=('D53_package_roundtrip','C83_linked_slots','C83_variable_fillet_edit')

def sha(p):
    with Path(p).open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def import_source(source):
    source=source.resolve();runner=source/'tools/s65_delta_ui/run_mega_c83.py'
    if sha(source/'SHA256SUMS.txt')!=MANIFEST or sha(runner)!=ORIGINAL_RUNNER:
        raise ValueError('Wrong original C83 source')
    sys.path.insert(0,str(runner.parent))
    import run_mega_c83 as c
    if Path(c.__file__).resolve()!=runner:raise ValueError('Wrong runner import')
    return c

def radius_inventory(rows):
    """Exact observed spinner names; disabled edge index must remain disabled."""
    by_name={}
    for name,enabled,ctl in rows:
        if name in by_name:raise ValueError('Duplicate dimension spinner: '+name)
        by_name[name]=(enabled,ctl)
    if set(by_name)!={'edge_index','radius_start','radius_end'} or by_name['edge_index'][0] or not all(by_name[k][0] for k in ('radius_start','radius_end')):
        raise ValueError('Unexpected fillet spinner inventory or anchor state')
    return [by_name[k][1] for k in ('radius_start','radius_end')]

def first_column_point(row,header):
    """Pick inside name column, never the visibility checkbox column."""
    lo=max(row.left,header.left);hi=min(row.right,header.right)
    if hi-lo<24 or row.height()<8:raise ValueError('Name column not safely clickable')
    return (lo+min(40,(hi-lo)//2),row.top+row.height()//2)

def install(c):
    r=c.r;w=c.w;old=r.old
    boundary=c.recovery.install(r)
    base=r.Session
    class RetrySession(base):
        def idle_main(self):
            h=self.hwnd(self.main)
            rows=w.native_windows(self.proc.pid)
            return any(x['handle']==h for x in rows) and not any(x['handle']!=h for x in rows)
        def menu_idle(self):
            h=self.hwnd(self.main)
            rows=w.native_windows(self.proc.pid)
            # A Qt popup can have an empty title. A titled dialog or native file
            # picker is never dismissed or acted on by this recovery.
            return any(x['handle']==h for x in rows) and not any(x['handle']!=h and (x['title'] or x['class']=='#32770') for x in rows)
        def sharing(self,action):
            if self.folder.name!='D53_package_roundtrip':return super().sharing(action)
            # Retry menu navigation only, never the actual package command.
            from pywinauto import mouse
            for attempt in range(1,4):
                w.wait_for(self.menu_idle,'no owned dialog before File menu',15)
                self.main.set_focus();self.keyboard.send_keys('{ESC}{ESC}')
                w.wait_for(self.idle_main,'File menu reset',10)
                self.control(self.main,'File',types={'MenuItem','MenuBar'}).click_input()
                try:
                    submenu=w.wait_for(lambda:self._menu_item('Reusable model packages'),'exact File submenu',6)
                    rect=submenu.rectangle();mouse.move(coords=(rect.left+rect.width()//2,rect.top+rect.height()//2));time.sleep(.5)
                    leaf=self._menu_item(action)
                    if leaf is None:
                        submenu.click_input()
                        leaf=w.wait_for(lambda:self._menu_item(action),'exact package leaf '+action,5)
                except w.Blocked as exc:
                    if not str(exc).startswith('UI control/state not observable:') or not self.menu_idle():raise
                    self.record_text(f'menu_retry_{len(self.evidence)}',str(exc));self.capture(f'menu_retry_{len(self.evidence)}');continue
                self.capture(f'package_menu_{len(self.evidence)}');leaf.click_input();return
            raise w.Blocked('Exact File package submenu unavailable after three attempts; no leaf dispatched')
        def select(self,p):
            if self.folder.name!='C83_linked_slots':return super().select(p)
            from pywinauto import mouse
            label=c.recovery.surface_label(p)
            w.wait_for(self.idle_main,'idle main before selecting sheet',15)
            self.body_mode()
            def verified():
                texts=[v for x in self.controls(self.main) if x.is_visible() and x.element_info.control_type in ('Text','Edit','Document') for v in old.values(x)]
                summary=f'Selected: {p["name"]}  |  Body mode'
                return any(w.normalize(v)==w.normalize(summary) for v in texts) and any('ID: '+p['id'] in v for v in texts)
            for attempt in range(1,4):
                if verified():break
                tree=self.control(self.main,'Design bodies tree',aid='S41ModelTree',types={'Tree','DataGrid','Table'})
                row=self.control(tree,label,types={'TreeItem','DataItem'},prefix=False)
                header=self.control(tree,'Bodies / components',types={'Header','HeaderItem'},prefix=False)
                xy=first_column_point(row.rectangle(),header.rectangle())
                mouse.click(button='left',coords=xy)
                try:w.wait_for(verified,'sheet selection identity in properties',4);break
                except w.Blocked as exc:
                    if not str(exc).startswith('UI control/state not observable:') or not self.idle_main():raise
                    self.capture(f'sheet_selection_retry_{len(self.evidence)}')
            if not verified():raise w.Blocked('Could not verify exact selected sheet ID; no modelling command dispatched')
            self.record_text(f'sheet_selection_{len(self.evidence)}',json.dumps({'name':p['name'],'id':p['id'],'verified_properties':True}));self.capture(f'sheet_selected_{len(self.evidence)}')
        def fields(self,d,kind=('Edit','Document')):
            if self.folder.name!='C83_variable_fillet_edit' or w.normalize(d.window_text())!=w.normalize('Feature dimensions: Variable-radius edge fillet'):
                return super().fields(d,kind)
            def find():
                rows=[(ctl.element_info.name,ctl.is_enabled(),ctl) for ctl in self.controls(d) if ctl.is_visible() and ctl.element_info.control_type=='Spinner']
                if not rows:return None
                try:return radius_inventory(rows)
                except ValueError:return None
            fields=w.wait_for(find,'exact enabled radius_start and radius_end spinners; disabled edge_index',12)
            self.record_text('fillet_spinner_inventory',json.dumps({'editable':[x.element_info.name for x in fields],'edge_index_disabled':True}));self.capture('fillet_radius_controls',d)
            # Existing test sorts by top, so verify the actual layout matches the expected parameter ordering.
            w.require(fields[0].rectangle().top<fields[1].rectangle().top,'Unexpected radius field layout')
            return fields
    r.Session=RetrySession
    r.CASES=dict(c.CASES);r.CASES['D64_boundary_patch']=boundary;r.SMOKE=c.SMOKE
    def gate(path,source):
        data,exe=c.gate(path,source)
        w.require(data['sourceManifestSha256']==MANIFEST and data['executableSha256']==EXE,'C83 HF1 requires exact original native build')
        return data,exe
    r.gate=gate
    return r

def main():
    ap=argparse.ArgumentParser(add_help=False);ap.add_argument('--source',type=Path,required=True);ap.add_argument('--only',nargs='+',required=True);a,_=ap.parse_known_args()
    if tuple(a.only)!=TARGETS:ap.error('HF1 must execute the exact three nonpassing scenarios in original order')
    c=import_source(a.source);r=install(c)
    return r.main(scope='C83 HF1 focused UI-only retry; original source and executable unchanged',runner_path=Path(__file__))
if __name__=='__main__':raise SystemExit(main())
