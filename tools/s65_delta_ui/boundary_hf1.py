"""S65 HF1 UI harness: exact body selection, explicit modifiers and isolated patch fixture."""
def exact_body(session,name,occurrence=None):
    tree=session.control(session.main,'Design bodies tree',aid='S41ModelTree',types={'Tree','DataGrid','Table'})
    label=f'{name} — occurrence {occurrence[:8]}' if occurrence else name
    row=session.control(tree,label,types={'TreeItem','DataItem'},prefix=False)
    row.click_input()


# Direct Windows input keeps the modifier held until Qt has processed release.
# Injected dependencies allow the entire sequence to be tested offline.
def click_selected(rect,coords,multi,click,key_state,key_event,pause):
    x,y=coords
    if not (0<=x<rect.width() and 0<=y<rect.height()):
        raise RuntimeError('Selection point outside viewport')
    if key_state():
        raise RuntimeError('Ctrl already held; release keyboard before testing')
    if not multi:
        click((rect.left+x,rect.top+y))
        pause(.25)
        return
    try:
        key_event(True)
        pause(.10)
        if not key_state():raise RuntimeError('Ctrl key-down was not observable')
        click((rect.left+x,rect.top+y))
        pause(.30)
        if not key_state():raise RuntimeError('Ctrl released before selection completed')
    finally:
        key_event(False)
        pause(.10)
    if key_state():raise RuntimeError('Ctrl release was not observable')

class ExplicitViewport:
    def __init__(self,session,widget,click,key_state,key_event,pause):
        self.session=session;self.widget=widget;self.click=click;self.key_state=key_state;self.key_event=key_event;self.pause=pause;self.count=0
    def __getattr__(self,name):return getattr(self.widget,name)
    def click_input(self,*,coords,key_down=''):
        if key_down not in ('','control'):raise RuntimeError('Unexpected modifier')
        click_selected(self.widget.rectangle(),coords,key_down=='control',self.click,self.key_state,self.key_event,self.pause)
        self.count+=1
        self.session.record_text('selection_click_'+str(self.count),str({'coords':coords,'ctrl':key_down=='control','ctrl_released':not self.key_state()}))
        self.session.capture('selection_click_'+str(self.count))

def install_viewport(r):
    import ctypes,time
    from pywinauto import mouse
    user32=ctypes.windll.user32
    vk=0x11
    def held():return bool(user32.GetAsyncKeyState(vk)&0x8000)
    def event(down):user32.keybd_event(vk,0,0 if down else 2,0)
    original_viewport=r.viewport
    def viewport(session,view,mode):
        widget=original_viewport(session,view,mode)
        return ExplicitViewport(session,widget,lambda coords:mouse.click(button='left',coords=coords),held,event,time.sleep)
    r.viewport=viewport

def boundary_isolated(r,s):
    # Build a single rectangular face with existing public UI commands. The box
    # is hidden rather than deleted, and its identity is checked throughout.
    s.box();_,original=s.save_scene('box_source',1)
    vp=r.viewport(s,'Top','Edges (inspection)')
    a,c,b,d=r.rectangle_bounds(vp)
    vp.click_input(coords=((a+b)//2,c))
    s.menu('Create','Extrude selected edge as a surface...')
    s.accept('Extrude selected edge as a surface',[0,40,0])
    s.body_mode();_,fixture=s.save_scene('surface_fixture',2)
    r.w.require(fixture[1].get('body_type')=='surface' and fixture[0]['geometry_token']==original[0]['geometry_token'],'Single-face fixture creation failed or box geometry changed')
    s.select(fixture[0]);s.menu('View','Hide selected bodies')
    _,before=s.save_scene('source',2)
    r.w.require(not before[0]['visible'] and before[1]['visible'],'Expected only planar fixture visible')
    r.unchanged(fixture,before)
    vp=r.viewport(s,'Top','Edges (inspection)');a,c,b,d=r.rectangle_bounds(vp)
    s.record_text('edge_rectangle',r.json.dumps([a,c,b,d]))
    pts=[((a+b)//2,c),(b,(c+d)//2),((a+b)//2,d),(a,(c+d)//2)]
    for i,pt in enumerate(pts):vp.click_input(coords=pt,key_down='control' if i else '')
    s.capture('selected_boundary')
    s.menu('Create','Fill selected edge boundary...')
    # Inspect the actual dialog immediately instead of waiting three minutes
    # for a confirmation string if the application has rejected the boundary.
    dialog=s.dialog('Boundary patch',timeout=90)
    def outcome():
        text='\n'.join(dict.fromkeys(v for ctl in s.controls(dialog) if ctl.is_visible() and ctl.element_info.control_type in ('Text','Edit','Document') for v in r.old.values(ctl)))
        if 'Create a detached positional-continuity surface patch' in text:return ('review',text)
        if text and any(token in text for token in ('Select 3','Edges must form','Selected edges must form','Cannot orient','Invalid patch edge','Duplicate patch edge','Missing patch endpoint','failed validity','stale')):return ('reject',text)
    status,text=r.w.wait_for(outcome,'boundary review or rejection',20)
    s.record_text('boundary_outcome',text)
    if status!='review':raise r.w.Blocked('Boundary selection/geometry rejected: '+text)
    s.close_dialog(dialog,'Yes');s.body_mode();path,after=s.save_scene('patch',3)
    r.w.require(after[2].get('body_type')=='surface' and after[2]['name']=='Boundary Patch','Expected detached surface')
    r.unchanged(before,after[:2]);r.w.require(not after[0]['visible'] and after[1]['visible'],'Source visibility changed')
    loaded=r.undo_reopen(s,before,after,path)
    r.w.require(loaded[2].get('body_type')=='surface' and not loaded[0]['visible'] and loaded[1]['visible'],'Surface type or fixture visibility lost on reopen')
