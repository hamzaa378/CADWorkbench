#!/usr/bin/env python3
"""Real Windows UIA acceptance. No in-process CAD bypass. PASS requires observed UI and/or saved scene evidence."""
import argparse, csv, hashlib, json, os, re, shutil, subprocess, sys, time, traceback
from pathlib import Path

class Blocked(RuntimeError): pass
class Failed(RuntimeError): pass

def sha(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()
def require(ok, message):
    if not ok: raise Failed(message)
def scene(path, count, movable=None, receipt=None):
    data=json.loads(path.read_text(encoding='utf-8-sig'));parts=data.get('parts')
    require(data.get('schema')=='cadworkbench.scene.v24' and data.get('units')=='mm' and isinstance(parts,list),'Unexpected saved scene schema')
    require(len(parts)==count,f'Saved {len(parts)} bodies; expected {count}')
    require(len({p.get('id') for p in parts})==count and all(p.get('id') and p.get('brep') and p.get('geometry_token') for p in parts),'Missing/duplicate body identity or geometry')
    if movable is not None:
        matches=[p for p in parts if (p.get('assembly_joint') or {}).get('type') in ('Revolute','Prismatic')]
        require(len(matches)==movable,f'Saved movable joints {len(matches)}; expected {movable}')
    if receipt:require(any(p.get(receipt) for p in parts),f'Missing {receipt} in saved project')
    return parts

def normalize(text):return ' '.join(text.replace('&','').replace('…','...').split()).casefold()
def wait_for(fn,label,timeout=20):
    deadline=time.monotonic()+timeout;last=''
    while time.monotonic()<deadline:
        try:
            v=fn()
            if v is not None and v is not False:return v
        except (Blocked,Failed):raise
        except Exception as e:last=str(e)
        time.sleep(.25)
    raise Blocked(f'UI control/state not observable: {label}. {last}')

def native_windows(pid):
    """Enumerate visible HWNDs including owned Qt modal top-level windows.

    Win32 captions are independent of UIA Name and ControlType. Never target
    a window owned by another process, even if its caption matches.
    """
    import ctypes
    from ctypes import wintypes
    u=ctypes.WinDLL('user32',use_last_error=True)
    callback=ctypes.WINFUNCTYPE(wintypes.BOOL,wintypes.HWND,wintypes.LPARAM)
    u.EnumWindows.argtypes=[callback,wintypes.LPARAM];u.EnumWindows.restype=wintypes.BOOL
    u.GetWindowThreadProcessId.argtypes=[wintypes.HWND,ctypes.POINTER(wintypes.DWORD)]
    u.GetWindowThreadProcessId.restype=wintypes.DWORD
    u.IsWindowVisible.argtypes=[wintypes.HWND];u.IsWindowVisible.restype=wintypes.BOOL
    u.GetWindowTextLengthW.argtypes=[wintypes.HWND];u.GetWindowTextLengthW.restype=ctypes.c_int
    u.GetWindowTextW.argtypes=[wintypes.HWND,wintypes.LPWSTR,ctypes.c_int];u.GetWindowTextW.restype=ctypes.c_int
    u.GetClassNameW.argtypes=[wintypes.HWND,wintypes.LPWSTR,ctypes.c_int];u.GetClassNameW.restype=ctypes.c_int
    u.GetWindow.argtypes=[wintypes.HWND,wintypes.UINT];u.GetWindow.restype=wintypes.HWND
    rows=[]
    @callback
    def collect(hwnd,unused):
        owner_pid=wintypes.DWORD();u.GetWindowThreadProcessId(hwnd,ctypes.byref(owner_pid))
        if owner_pid.value==pid and u.IsWindowVisible(hwnd):
            title=ctypes.create_unicode_buffer(u.GetWindowTextLengthW(hwnd)+1)
            cls=ctypes.create_unicode_buffer(256)
            u.GetWindowTextW(hwnd,title,len(title));u.GetClassNameW(hwnd,cls,len(cls))
            rows.append({'handle':int(hwnd),'title':title.value,'class':cls.value,'owner':int(u.GetWindow(hwnd,4) or 0)})
        return True
    if not u.EnumWindows(collect,0):raise OSError('EnumWindows failed')
    return rows

def matching_windows(rows,title,prefix=False):
    target=normalize(title)
    return [r for r in rows if (normalize(r['title']).startswith(target) if prefix else normalize(r['title'])==target)]

# Qt IDs can be shared by several unnamed QPushButtons. Match the ID AND
# exact caption; the native title-bar Close has a different (empty) ID.
DIALOG_CLOSE_IDS={
    'transmission and screw sizing':'QApplication.S41TransmissionDialog.QPushButton',
    'linear stock cutting plan — frames, profiles and bars':'QApplication.S39LinearStockDialog.QPushButton',
}

def dialog_close_id(title):
    return DIALOG_CLOSE_IDS.get(normalize(title))

def select_file_control(controls,kind,button=None):
    """Use actual native file-dialog IDs; reject dropdown arrows and ambiguity."""
    candidates=[]
    for c in controls:
        e=c.element_info
        if not c.is_visible() or not c.is_enabled():continue
        n=normalize(e.name or '')
        if kind=='filename':
            if e.control_type=='Edit' and n in ('file name:','file name'):
                candidates.append(c)
        elif kind=='confirm':
            if e.automation_id=='1' and e.control_type in ('Button','SplitButton') and n==normalize(button):
                candidates.append(c)
        else:raise ValueError(kind)
    if kind=='filename':
        preferred=[c for c in candidates if c.element_info.automation_id=='1148']
        if preferred:candidates=preferred
    if len(candidates)>1:raise Blocked('Ambiguous native file dialog '+kind)
    return candidates[0] if candidates else None

class Session:
    def __init__(self,exe,gate,folder):
        self.exe=exe;self.gate=gate;self.folder=folder;self.proc=None;self.evidence=[]
    def start(self):
        from pywinauto import Desktop, keyboard
        self.desktop=Desktop(backend='uia');self.keyboard=keyboard
        profile=self.folder/'profile';profile.mkdir();(profile/'.cadworkbench-qa-profile').write_text('isolated S51 delta QA profile\n')
        env=os.environ.copy();env['CADWORKBENCH_QA_PROFILE']=str(profile);env['PATH']=self.gate['runtimeBin']+os.pathsep+env.get('PATH','');env['QT_PLUGIN_PATH']=self.gate['qtPluginPath'];env['QT_QPA_PLATFORM_PLUGIN_PATH']=str(Path(self.gate['qtPluginPath'])/'platforms')
        self.proc=subprocess.Popen([str(self.exe)],cwd=self.folder,env=env,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
        self.main=wait_for(lambda:self.window('CADWorkbench v',prefix=True),'main CADWorkbench window',60);self.main.maximize();self.main.set_focus()
        self.capture('00_launched',self.main);self.log_windows('launch')
    def windows(self):
        if self.proc.poll() is not None:raise Failed(f'Launched application exited unexpectedly: {self.proc.returncode}')
        # Keep UIA enumeration for popup menus; use HWNDs for dialog discovery.
        return [w for w in self.desktop.windows(process=self.proc.pid) if w.is_visible()]
    def window(self,title,prefix=False):
        if self.proc.poll() is not None:raise Failed(f'Application exited: {self.proc.returncode}')
        rows=native_windows(self.proc.pid)
        matches=matching_windows(rows,title,prefix)
        if len(matches)>1:raise Blocked(f'Ambiguous native caption {title}: {matches}')
        if matches:
            row=matches[0]
            # Direct ElementFromHandle via UIA backend, not desktop tree discovery.
            w=self.desktop.window(handle=row['handle']).wrapper_object()
            if int(w.element_info.process_id)!=self.proc.pid:raise Blocked('UIA handle resolved to unexpected process')
            return w
        # Some Qt accessibility objects are nested under the main window.
        found=[]
        for w in self.windows():
            for c in [w,*w.descendants(control_type='Window')]:
                n=normalize(c.element_info.name or c.window_text());t=normalize(title)
                if (n.startswith(t) if prefix else n==t) and c.is_visible() and int(c.element_info.process_id)==self.proc.pid:
                    if not any(c.element_info==old.element_info for old in found):found.append(c)
        if len(found)==1:return found[0]
        if len(found)>1:raise Blocked(f'Ambiguous UIA window caption: {title}')
        return None
    def dialog(self,title,timeout=30,prefix=False):
        d=wait_for(lambda:self.window(title,prefix),title,timeout)
        self.log_windows('found '+title)
        return d
    def log_windows(self,label):
        try:
            rows=native_windows(self.proc.pid)
            with (self.folder/'window_trace.jsonl').open('a',encoding='utf-8') as f:f.write(json.dumps({'step':label,'windows':rows})+'\n')
        except Exception:pass
    def dump_diagnostics(self):
        self.log_windows('blocked or failed')
        rows=[]
        try:
            for r in native_windows(self.proc.pid):
                entry=dict(r);rows.append(entry)
                try:
                    w=self.desktop.window(handle=r['handle']).wrapper_object()
                    entry['controls']=[{'name':c.element_info.name,'id':c.element_info.automation_id,'type':c.element_info.control_type,'visible':c.is_visible(),'enabled':c.is_enabled()} for c in self.controls(w)[:400]]
                except Exception as e:entry['uia_error']=str(e)
            (self.folder/'control_tree.json').write_text(json.dumps(rows,indent=2),encoding='utf-8')
        except Exception as e:(self.folder/'control_tree_error.txt').write_text(str(e),encoding='utf-8')
    def controls(self,parent):
        return [parent,*parent.descendants()]
    def control(self,parent,name=None,aid=None,types=None,prefix=False,timeout=15):
        def get():
            by_id=[];by_name=[]
            for c in self.controls(parent):
                e=c.element_info
                if types and e.control_type not in types:continue
                if not c.is_visible():continue
                if aid and e.automation_id==aid:by_id.append(c)
                if name:
                    a=normalize(e.name or c.window_text());b=normalize(name)
                    if (a.startswith(b) if prefix else a==b):by_name.append(c)
            for candidates in (by_id,by_name):
                if len(candidates)==1:return candidates[0]
                if len(candidates)>1:raise Blocked(f'Ambiguous control: {aid or name}')
            return None
        return wait_for(get,aid or name or 'control',timeout)
    def menu(self,menu,action):
        self.main.set_focus();top=self.control(self.main,menu,types={'MenuItem','MenuBar'});top.click_input()
        def find():
            for w in self.windows():
                for c in self.controls(w):
                    if c.element_info.control_type=='MenuItem' and normalize(c.element_info.name)==normalize(action) and c.is_visible():return c
            return None
        item=wait_for(find,menu+' > '+action,15)
        require(item.is_enabled(),'Menu action unexpectedly disabled: '+action);item.click_input()
    def button(self,parent,name):
        aid=dialog_close_id(parent.element_info.name or parent.window_text()) if normalize(name)=='close' else None
        if aid:
            # Both conditions are mandatory; no ID-only or name-only fallback.
            def find_close():
                candidates=[c for c in self.controls(parent)
                            if c.element_info.control_type=='Button'
                            and c.element_info.automation_id==aid
                            and normalize(c.element_info.name or '')==normalize(name)
                            and int(c.element_info.process_id)==self.proc.pid
                            and c.is_visible()]
                if len(candidates)>1:raise Blocked('Ambiguous dialog button (ID + caption): '+aid+' / '+name)
                return candidates[0] if candidates else None
            c=wait_for(find_close,aid+' / '+name,15)
        else:c=self.control(parent,name,types={'Button'})
        require(c.is_enabled(),'Button disabled: '+name)
        hwnd=int(parent.element_info.handle or 0) if aid else 0
        c.click_input()
        if aid and hwnd:
            wait_for(lambda:not any(w['handle']==hwnd for w in native_windows(self.proc.pid)),name+' closed dialog',15)
    def text(self,parent,name,aid):
        c=self.control(parent,name,aid=aid)
        values=[]
        for func in (lambda:c.iface_value.CurrentValue,lambda:c.iface_text.DocumentRange.GetText(-1),lambda:c.get_value(),lambda:c.window_text()):
            try:
                v=func()
                if isinstance(v,str) and v.strip() and normalize(v)!=normalize(name):values.append(v)
            except Exception:pass
        if not values:raise Blocked('Text unavailable to UIA: '+name)
        return max(values,key=len)
    def set_text(self,parent,name,aid,text):
        c=self.control(parent,name,aid=aid,types={'Edit','Document'});c.set_focus()
        def equal():
            try:return self.text(parent,name,aid).replace('\r\n','\n').rstrip('\n')==text.rstrip('\n')
            except Exception:return False
        try:c.set_edit_text(text)
        except Exception:pass
        if not equal():
            c.click_input();self.keyboard.send_keys('^a')
            # Escape pywinauto metacharacters; literal newlines use Enter.
            keys=''.join('{ENTER}' if ch=='\n' else '{'+ch+'}' if ch in '+^%~(){}' else ch for ch in text)
            self.keyboard.send_keys(keys,with_spaces=True,pause=.002)
        wait_for(equal,'verified input '+name,5)
    def capture(self,label,window=None):
        path=self.folder/(label+'.png')
        try:(window or self.main).capture_as_image().save(path)
        except Exception as e:raise Blocked('Screenshot capture failed: '+str(e))
        self.evidence.append(path.name)
    def record_text(self,label,value):
        p=self.folder/(label+'.txt');p.write_text(value,encoding='utf-8');self.evidence.append(p.name)
    def file_dialog(self,title,path,button,expected_hwnd=None):
        def locate():
            rows=native_windows(self.proc.pid);matches=matching_windows(rows,title)
            if len(matches)>1:raise Blocked('Ambiguous native file dialog: '+title)
            if matches:
                row=matches[0]
                if expected_hwnd is not None and row['handle']!=expected_hwnd:raise Blocked('File dialog HWND changed after owner verification')
                if row['class']!='#32770' or not row['owner'] or not any(w['handle']==row['owner'] for w in rows):
                    raise Blocked('Unexpected file dialog class or owner: '+title)
                return row
            return None
        row=wait_for(locate,title,30);self.log_windows('found native file dialog '+title)
        hwnd=row['handle'];pid=self.proc.pid
        def roots():
            # ElementFromHandle can fail with the UIA event-subscriber HRESULT.
            # Resolve the same window under its native owner as a second route.
            try:
                w=self.desktop.window(handle=hwnd).wrapper_object()
                if int(w.element_info.process_id)==pid and int(w.element_info.handle or 0)==hwnd:
                    yield w
            except Exception:pass
            try:
                owner=self.desktop.window(handle=row['owner']).wrapper_object()
                matches=[]
                for w in owner.descendants(control_type='Window'):
                    e=w.element_info
                    if int(e.process_id)==pid and int(e.handle or 0) in (0,hwnd) and normalize(e.name)==normalize(title):
                        if not any(w.element_info==v.element_info for v in matches):matches.append(w)
                if len(matches)>1:raise Blocked('Ambiguous owned file dialog accessibility roots')
                if matches:yield matches[0]
            except Blocked:raise
            except Exception:pass
        def find(kind):
            for d in roots():
                try:
                    c=select_file_control(self.controls(d),kind,button)
                    if c is not None:
                        if int(c.element_info.process_id)!=pid:raise Blocked('Foreign file dialog control')
                        return c
                except Blocked:raise
                except Exception:continue
            return None
        field=wait_for(lambda:find('filename'),'native filename Edit',15)
        field.set_focus()
        try:field.set_edit_text(str(path))
        except Exception:
            field.click_input();self.keyboard.send_keys('^a')
            keys=''.join('{'+ch+'}' if ch in '+^%~(){}' else ch for ch in str(path))
            self.keyboard.send_keys(keys,with_spaces=True)
        def path_confirmed():
            c=find('filename')
            if c is None:return False
            for get in (lambda:c.iface_value.CurrentValue,lambda:c.get_value(),lambda:c.window_text()):
                try:
                    v=get()
                    if isinstance(v,str) and os.path.normcase(v.strip('"'))==os.path.normcase(str(path)):return True
                except Exception:pass
            return False
        wait_for(path_confirmed,'verified native filename '+path.name,10)
        accept=wait_for(lambda:find('confirm'),'native '+button+' action ID 1',15)
        # A split button exposes two separate dropdown arrows named Open. Invoke
        # the actual ID=1 default action, not an arrow. If Invoke is unsupported,
        # submit the verified filename with Enter from its own focused edit.
        try:invoke=accept.iface_invoke
        except Exception:invoke=None
        if invoke is not None:
            invoke.Invoke()
        else:
            field=wait_for(lambda:find('filename'),'native filename before Enter',5)
            field.set_focus()
            if not path_confirmed():raise Blocked('Filename changed before confirmation')
            self.keyboard.send_keys('{ENTER}')
        wait_for(lambda:not any(w['handle']==hwnd for w in native_windows(pid)),title+' closed after '+button,30)
        self.log_windows('confirmed native file dialog '+title)
    def save(self,name,count,movable=None,receipt=None,as_new=False):
        p=self.folder/(name+'.cadscene');require(not p.exists(),'Refusing to overwrite evidence scene')
        if as_new:self.menu('File','Save As...')
        else:self.main.set_focus();self.keyboard.send_keys('^s')
        self.file_dialog('Save project',p,'Save')
        wait_for(lambda:p.is_file() and p.stat().st_size>0,'saved CAD scene',90)
        # QSaveFile publishes only after successful commit.
        parts=scene(p,count,movable,receipt);self.evidence.append(p.name);self.capture(name+'_viewport');return p,parts
    def save_current(self,p,count,movable=None,receipt=None):
        previous=sha(p);self.main.set_focus();self.keyboard.send_keys('^s');wait_for(lambda:sha(p)!=previous,'updated CAD scene',60)
        return scene(p,count,movable,receipt)
    def select_first_body(self,name,occurrence=None):
        tree=self.control(self.main,'Design bodies tree',aid='S41ModelTree',types={'Tree','DataGrid','Table'})
        label=f'{name} — occurrence {occurrence[:8]}' if occurrence else name
        row=self.control(tree,label,types={'TreeItem','DataItem'},prefix=not bool(occurrence));row.click_input()
    def close(self):
        if self.proc and self.proc.poll() is None:
            # Only the process started for this isolated test; never touch another CAD process.
            try:self.proc.terminate();self.proc.wait(timeout=8)
            except Exception:self.proc.kill();self.proc.wait(timeout=5)
