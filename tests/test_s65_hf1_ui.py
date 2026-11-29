import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"tools"/"s65_delta_ui"))
import unittest
from boundary_hf1 import exact_body, click_selected, ExplicitViewport
class Row:
    def __init__(self,name):self.name=name;self.clicked=False
    def click_input(self):self.clicked=True
class Fake:
    def __init__(self,names):self.main=object();self.tree=object();self.rows=[Row(n) for n in names]
    def control(self,parent,name,aid=None,types=None,prefix=False):
        if aid=='S41ModelTree':return self.tree
        assert parent is self.tree and types=={'TreeItem','DataItem'}
        matches=[r for r in self.rows if (r.name.startswith(name) if prefix else r.name==name)]
        if len(matches)!=1:raise RuntimeError('ambiguous or missing')
        return matches[0]
class Tests(unittest.TestCase):
    def test_recorded_tree(self):
        s=Fake(['Box','Box Copy','Box Copy 2']);exact_body(s,'Box');self.assertEqual([x.clicked for x in s.rows],[True,False,False])
    def test_copy(self):
        s=Fake(['Box','Box Copy','Box Copy 2']);exact_body(s,'Box Copy');self.assertEqual([x.clicked for x in s.rows],[False,True,False])
    def test_occurrence(self):
        s=Fake(['Bracket — occurrence abcdef12','Bracket — occurrence 12345678']);exact_body(s,'Bracket','1234567890');self.assertTrue(s.rows[1].clicked)
    def test_duplicate_rejected(self):
        s=Fake(['Box','Box']);self.assertRaises(RuntimeError,exact_body,s,'Box');self.assertFalse(any(x.clicked for x in s.rows))
    def test_no_prefix_fallback(self):
        s=Fake(['Box Copy','Box Copy 2']);self.assertRaises(RuntimeError,exact_body,s,'Box');self.assertFalse(any(x.clicked for x in s.rows))

class Rect:
    left=100;top=200
    def width(self):return 500
    def height(self):return 300
class Input:
    def __init__(self):self.held=False;self.events=[];self.fail=False;self.ignore=False
    def state(self):return self.held
    def event(self,down):
        self.events.append(('ctrl',down))
        if not self.ignore:self.held=down
    def click(self,p):
        self.events.append(('click',p,self.held))
        if self.fail:raise RuntimeError('mouse error')
    def pause(self,t):self.events.append(('pause',t,self.held))
    def run(self,coords=(30,50),multi=True):
        click_selected(Rect(),coords,multi,self.click,self.state,self.event,self.pause)
class SelectionTests(unittest.TestCase):
    def test_initial_click(self):
        f=Input();f.run(multi=False)
        self.assertIn(('click',(130,250),False),f.events);self.assertFalse(f.held)
    def test_ctrl_across_mouse_and_pause(self):
        f=Input();f.run()
        self.assertEqual(f.events,[('ctrl',True),('pause',.10,True),('click',(130,250),True),('pause',.30,True),('ctrl',False),('pause',.10,False)])
    def test_release_on_mouse_failure(self):
        f=Input();f.fail=True
        with self.assertRaises(RuntimeError):f.run()
        self.assertFalse(f.held);self.assertIn(('ctrl',False),f.events)
    def test_key_down_not_observed(self):
        f=Input();f.ignore=True
        with self.assertRaises(RuntimeError):f.run()
        self.assertFalse(any(e[0]=='click' for e in f.events))
    def test_outside_viewport(self):
        f=Input()
        with self.assertRaises(RuntimeError):f.run(coords=(500,20))
        self.assertEqual(f.events,[])
    def test_preheld_ctrl(self):
        f=Input();f.held=True
        with self.assertRaises(RuntimeError):f.run()
        self.assertEqual(f.events,[])
    def test_four_boundary_clicks(self):
        f=Input()
        for i,pt in enumerate([(250,20),(470,150),(250,280),(30,150)]):
            f.run(coords=pt,multi=bool(i))
        self.assertEqual([e[2] for e in f.events if e[0]=='click'],[False,True,True,True])
        self.assertFalse(f.held)


import unittest
from types import SimpleNamespace
from boundary_hf1 import boundary_isolated

class Rejected(Exception): pass
class Failed(Exception): pass
class FakeViewport:
    def __init__(self,s): self.s=s
    def click_input(self,**kw):self.s.steps.append(('click',kw))
class FakeSession:
    def __init__(self,reject=False,bad_fixture=False):
        self.steps=[];self.text='Edges must form one simple ordered closed loop' if reject else 'Create a detached positional-continuity surface patch?';self.bad_fixture=bad_fixture
    def box(self):self.steps.append('box')
    def save_scene(self,name,count):
        self.steps.append(('save',name,count))
        parts=[dict(id='box',geometry_token='a',visible=name in ('box_source','surface_fixture'))]
        if count>=2:parts.append(dict(id='face',geometry_token='b',visible=True,body_type='solid' if self.bad_fixture else 'surface'))
        if count==3:parts.append(dict(id='patch',geometry_token='c',visible=True,body_type='surface',name='Boundary Patch'))
        return name,parts
    def menu(self,*a):self.steps.append(a)
    def accept(self,*a):self.steps.append(a)
    def body_mode(self):pass
    def select(self,p):self.steps.append(('select',p['id']))
    def record_text(self,*a):self.steps.append(a)
    def capture(self,*a):pass
    def dialog(self,*a,**kw):return 'dialog'
    def controls(self,d):return [SimpleNamespace(is_visible=lambda:True,element_info=SimpleNamespace(control_type='Text'))]
    def close_dialog(self,*a):self.steps.append(a)

def require(v,msg):
    if not v:raise Failed(msg)
def unchanged(a,b):require([(p['id'],p['geometry_token']) for p in a]==[(p['id'],p['geometry_token']) for p in b],'changed')
def fake_runner(s):
    import json
    return SimpleNamespace(viewport=lambda *_:FakeViewport(s),rectangle_bounds=lambda _: (20,30,420,230),json=json,w=SimpleNamespace(require=require,Blocked=Rejected,wait_for=lambda fn,*a:fn()),old=SimpleNamespace(values=lambda _: [s.text]),unchanged=unchanged,undo_reopen=lambda sess,b,a,p:(sess.steps.append(('undo_reopen',p)) or a))
class FixtureTests(unittest.TestCase):
    def test_full_fixture_and_assertions(self):
        s=FakeSession();boundary_isolated(fake_runner(s),s)
        self.assertIn(('View','Hide selected bodies'),s.steps)
        self.assertIn(('save','source',2),s.steps);self.assertIn(('save','patch',3),s.steps)
        self.assertIn(('undo_reopen','patch'),s.steps)
        clicks=[v[1] for v in s.steps if isinstance(v,tuple) and v[0]=='click']
        self.assertEqual(clicks[1:],[dict(coords=(220,30),key_down=''),dict(coords=(420,130),key_down='control'),dict(coords=(220,230),key_down='control'),dict(coords=(20,130),key_down='control')])
    def test_rejection_not_pass(self):
        s=FakeSession(reject=True)
        with self.assertRaises(Rejected):boundary_isolated(fake_runner(s),s)
        self.assertNotIn(('dialog','Yes'),s.steps);self.assertNotIn(('save','patch',3),s.steps)
    def test_wrong_fixture_not_pass(self):
        s=FakeSession(bad_fixture=True)
        with self.assertRaises(Failed):boundary_isolated(fake_runner(s),s)
        self.assertNotIn(('Create','Fill selected edge boundary...'),s.steps)
if __name__=='__main__':unittest.main()
