#!/usr/bin/env python3
"""S52–64 UI delta candidates; actual UI only, no historical test rerun.
Each case has independent application/profile and saves evidence outside source.
"""
import argparse, collections, csv, json, math, os, re, subprocess, sys, time, traceback, zipfile
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools'/'s51_delta_ui'))
import run_delta as old
import windows_base as w
sys.path.insert(0,str(ROOT/'tools'))
import model_package53 as pkg
import boundary_hf1 as hf1

class Session(old.Delta):
    select_first_body = hf1.exact_body
    def control(self,parent,name=None,aid=None,types=None,prefix=False,timeout=15):
        def find():
            by_id=[];by_name=[]
            for c in self.controls(parent):
                e=c.element_info
                if (types and e.control_type not in types) or not c.is_visible():continue
                if aid and (e.automation_id or '').split('.')[-1]==aid:by_id.append(c)
                if name:
                    a=w.normalize(e.name or c.window_text());b=w.normalize(name)
                    if (a.startswith(b) if prefix else a==b):by_name.append(c)
            for rows in (by_id,by_name):
                if len(rows)>1:raise w.Blocked('Ambiguous control '+str(aid or name))
                if rows:return rows[0]
        return w.wait_for(find,aid or name or 'control',timeout)
    def sharing(self,action):
        self.menu('File','Reusable model packages')
        c=w.wait_for(lambda:self._menu_item(action),action,15);c.click_input()
    def _menu_item(self,name):
        rows=old.unique([c for win in self.windows() for c in self.controls(win) if c.element_info.control_type=='MenuItem' and c.is_visible() and w.normalize(c.element_info.name or '')==w.normalize(name)])
        if len(rows)>1:raise w.Blocked('Ambiguous submenu '+name)
        return rows[0] if rows and rows[0].is_enabled() else None
    def fields(self,d,kind=('Edit','Document')):
        cs=[]
        for c in self.controls(d):
            if c.element_info.control_type not in kind or not c.is_visible() or not c.is_enabled():continue
            try:
                if c.iface_value.CurrentIsReadOnly:continue
            except Exception:pass
            cs.append(c)
        return old.unique(cs)
    def multiline(self,title,text):
        d=self.dialog(title);cs=self.fields(d)
        if len(cs)!=1:raise w.Blocked(f'{title}: expected one editable text control, got {len(cs)}')
        c=cs[0]
        def same():return any(v.replace('\r\n','\n').rstrip('\n')==text.rstrip('\n') for v in old.values(c))
        try:c.set_edit_text(text)
        except Exception:pass
        if not same():
            c.click_input();self.keyboard.send_keys('^a');self.keyboard.send_keys(''.join('{ENTER}' if ch=='\n' else '{'+ch+'}' if ch in '+^%~(){}' else ch for ch in text),with_spaces=True,pause=.002)
        w.wait_for(same,'multiline input readback',10);self.record_text('input_'+str(len(self.evidence)),text);self.close_dialog(d,'OK')
    def choice(self,title,index=0):
        d=self.dialog(title)
        cs=old.unique([c for c in self.controls(d) if c.element_info.control_type=='ComboBox' and c.is_visible() and c.is_enabled()])
        if len(cs)!=1:raise w.Blocked('Expected one selector in '+title)
        c=cs[0];c.set_focus();self.keyboard.send_keys('{HOME}'+'{DOWN}'*index)
        if title=='Planar engineering worksheet':
            expected=('Nominal convex contour','Flat sheet bend band','Nominal convex pocket')[index]
            w.wait_for(lambda:any(expected==v.strip() for v in old.values(c)),'worksheet choice readback',8)
        self.capture('choice_'+str(len(self.evidence)),d);self.close_dialog(d,'OK')
    def file(self,title,path,button='Open',parent=None):
        self.file_dialog(title,path,button,parent=parent)
    def msg(self,title,fragment,button='OK'):
        d=self.dialog(title,timeout=90);self.report(d,fragment);self.close_dialog(d,button)
    def box(self,dimensions=(60,40,10)):
        self.menu('Create','Box...');self.accept('Create Box',dimensions)
    def top_face(self):
        self.menu('View','Top');self.menu('View','Fit all');self.menu('Select','Faces (inspection)')
        vp=self.control(self.main,aid='CadViewport');r=vp.rectangle();w.require(r.width()>100 and r.height()>100,'Viewport too small')
        vp.click_input(coords=(r.width()//2,r.height()//2));self.capture('face_'+str(len(self.evidence)))
    def body_mode(self):self.menu('Select','Bodies (editable)')
    def new(self):
        self.menu('File','New');w.wait_for(lambda:any('untitled' in w.normalize(x['title']) for x in w.native_windows(self.proc.pid)),'new project',30)

def read(p):return json.loads(p.read_text(encoding='utf-8-sig'))
def unchanged(a,b):w.require(old.snapshot(a)==old.snapshot(b),'Geometry or joint identity changed')
def undo_reopen(s,before,after,path):
    s.body_mode();s.menu('Edit','Undo');_,undo=s.save_scene('undo',len(before));unchanged(before,undo)
    s.menu('Edit','Redo');_,redo=s.save_scene('redo',len(after));unchanged(after,redo)
    s.reopen(path);_,loaded=s.save_scene('reopened',len(after));unchanged(after,loaded);return loaded

def contour(s):
    s.menu('Inspect','Nominal external contour planner...');d=s.dialog('Nominal external contour planner');export='Export unissued CSV...';w.require(not s.button_obj(d,export).is_enabled(),'Unreviewed export enabled');s.button(d,'Review contour path');t=s.report(d,'21 moves');p=s.export(d,export,'Export unissued contour path','contour.csv');distance=old.neutral_csv(p,21,3,'contour');w.require(f'{distance:.3f} mm travel' in t,'Contour report mismatch');s.named_number(d,'Blind depth (mm)',10);w.require(not s.button_obj(d,export).is_enabled(),'Stale export enabled');s.button(d,'Review contour path');w.require(not s.button_obj(d,export).is_enabled(),'Through-depth accepted');s.close_dialog(d)

def config(s):
    s.menu('Create','Constrained rectangle + editable extrusion...');s.accept('Constrained rectangle extrusion',[40,30,20]);_,base=s.save_scene('base',1);s.select(base[0]);s.menu('Edit','Engineering equation worksheet...');d=s.dialog('Engineering equation worksheet — coordinated revision');s.button(d,'Compare configurations...');c=s.dialog('Compare independent parameter configurations',parent=d);s.set_text(c,'Configuration values',None,'55\n65\n75');s.button(c,'Preview each geometry');s.report(c,'3 of 3 independent geometry previews succeeded');s.button(c,'Save selected configuration...');p=s.folder/'config.json';s.file('Save named configuration',p,'Save',c);w.wait_for(p.is_file,'configuration export');data=read(p);w.require(data['schema']=='cad-configuration-52-v1' and len(data['bindings'])>0,'Bad configuration export');s.button(c,'Preview saved configuration...');s.file('Preview saved configuration',p,parent=c);s.report(c,'Saved configuration re-evaluated');s.close_dialog(c,'Load selected into worksheet');w.require(not s.button_obj(d,'Apply reviewed revision').is_enabled(),'Missing fresh review');s.button(d,'Preview actual geometry');w.wait_for(lambda:s.button_obj(d,'Apply reviewed revision').is_enabled(),'apply enabled',90);s.button(d,'Apply reviewed revision');s.close_dialog(s.dialog('Apply equation worksheet',parent=d),'Yes');_,after=s.save_scene('applied',1);w.require(base[0]['id']==after[0]['id'] and base[0]['geometry_token']!=after[0]['geometry_token'],'Configuration did not revise body')

def motion(s,store=False):
    _,parts,_=old.conveyor(s);js=old.joints(parts);linear=next(p for p in js if not old.rotary(p));ratio=180/(math.pi*50)
    inv=[{'id':p['id'],'occurrence':p['occurrence_id'],'type':old.joint(p)['type'],'minimum':old.bounds(p)[0],'maximum':old.bounds(p)[1]} for p in js];links=[{'leader':linear['id'],'follower':p['id'],'ratio':ratio,'leader_anchor':0,'follower_anchor':0} for p in js if old.rotary(p)]
    p=s.folder/'links.json';p.write_text(json.dumps({'schema':'cad-absolute-links-49-v1','inventory':inv,'links':links}));s.menu('Assembly','Review absolute-anchor motion links...');d=s.dialog('Review absolute-anchor motion links');s.button(d,'Load link recipe...');s.file('Load absolute link recipe',p,parent=d);s.report(d,'Recipe loaded against stable identities');s.button(d,'Analyse root limits');s.report(d,'Analytical root intervals');
    if not store:
        s.close_dialog(d);_,after=s.save_scene('analysed',22,3);unchanged(parts,after);return
    s.button(d,'Store project links');s.report(d,'Project links stored');s.close_dialog(d);path,after=s.save_scene('stored',22,3);unchanged(parts,after);saved=read(path)['motion_links_64'];w.require(saved['schema']=='cad-project-motion-64-v1' and len(saved['links'])==2,'Saved graph mismatch');s.reopen(path);s.menu('Assembly','Review absolute-anchor motion links...');d=s.dialog('Review absolute-anchor motion links');s.button(d,'Load project links');s.report(d,'Project links loaded');s.button(d,'Review linked pose...');c=s.dialog('Review linked static target pose',parent=d);s.named_number(c,'Independent target coordinate',300);s.button(c,'Review target');s.report(c,'3 changed joints');s.close_dialog(c,'Apply reviewed target');_,posed=s.save_scene('posed',22,3);w.require(read(s.folder/'posed.cadscene')['motion_links_64']==saved,'Pose lost graph');w.require(all(old.near(old.coord(q),300*ratio if old.rotary(q) else 300,1e-4) and old.keys(q)==old.keys(next(x for x in js if x['id']==q['id'])) for q in old.joints(posed)),'Incorrect coordinates or changed tracks');s.menu('Assembly','Review absolute-anchor motion links...');d=s.dialog('Review absolute-anchor motion links');s.button(d,'Clear project links');s.report(d,'Saved project links cleared');s.close_dialog(d);p,cleared=s.save_scene('cleared',22,3);w.require('motion_links_64' not in read(p),'Graph not cleared');unchanged(posed,cleared)

def publish(s,name,version,dimensions=None):
    if dimensions:s.box(dimensions)
    path,parts=s.save_scene(name+'_source',1);s.sharing('Publish saved model package...');s.accept('Publish reusable model package',['S65Mount','QA',version,'Shared for testing'],button='Save');p=s.folder/(name+'.cadmodel');s.file('Publish new model package',p,'Save');w.wait_for(p.is_file,'published package');header,scene=pkg.read(p);w.require(header['version']==version and scene==path.read_bytes(),'Package bytes or version differ');return p,parts

def packages(s):
    p,parts=publish(s,'first','1',(20,10,5));s.sharing('Extract editable model copy...');s.file('Open reusable model package',p);s.msg('Review shared model','Checksum verified','Yes');out=s.folder/'extracted.cadscene';s.file('Save independent editable project',out,'Save');w.wait_for(out.is_file,'extracted model');w.require(out.read_bytes()==pkg.read(p)[1],'Editable copy differs');s.sharing('Compare model package revisions...');s.file('Choose first model revision',p);s.file('Choose second model revision',p);s.msg('Compare model package revisions','Same declared revision and scene bytes.','Close');s.sharing('Insert model as assembly snapshot...');s.file('Insert independent assembly snapshot',p);s.msg('Review shared model','Insert a frozen independent assembly','Yes');d=s.dialog('Insert assembly snapshot | placement review');s.button(d,'Review placement');w.require(not s.button_obj(d,'Insert reviewed module').is_enabled(),'Duplicate overlap allowed');s.named_number(d,'S47ModuleX',100);s.button(d,'Review placement');w.wait_for(lambda:s.button_obj(d,'Insert reviewed module').is_enabled(),'snapshot approval',90);s.close_dialog(d,'Insert reviewed module');_,after=s.save_scene('inserted',2);w.require(after[0]['id']==parts[0]['id'] and after[1]['id']!=parts[0]['id'],'Snapshot identities invalid')

def conflict(s):
    a,_=publish(s,'first','1',(20,10,5));s.new();b,_=publish(s,'other','1',(25,10,5));s.sharing('Compare model package revisions...');s.file('Choose first model revision',a);s.file('Choose second model revision',b);s.msg('Compare model package revisions','CONFLICT: same declared name','Close');bad=s.folder/'bad.cadmodel';bad.write_bytes(a.read_bytes()[:-1]+bytes([a.read_bytes()[-1]^1]));s.sharing('Extract editable model copy...');s.file('Open reusable model package',bad);s.msg('Extract reusable model','checksum mismatch','OK')

def external(s):
    a,_=publish(s,'first','1',(20,10,5));s.new();b,_=publish(s,'next','2',(25,10,5));s.new()
    for x in (0,40):
        s.sharing('Insert revision-bound single-solid model...');s.file('Choose trusted single-solid model package',a);s.msg('Review external model package','Checksum verified','Yes');s.accept('External model placement',[x,0,0,0]);s.msg('Review external component transaction','UNISSUED','Yes')
    _,before=s.save_scene('bound',2);w.require(all(x.get('external_component_62',{}).get('version')=='1' for x in before),'Missing bound revision');s.select(before[0]);s.sharing('Adopt external component revision...');s.file('Choose exact ORIGINAL package',a);s.msg('Review external model package','Checksum verified','Yes');s.file('Choose PROPOSED package revision',b);s.msg('Review external model package','Checksum verified','Yes');s.msg('Review external component transaction','2 occurrences','Yes');path,after=s.save_scene('adopted',2);w.require(old.identities(before)==old.identities(after) and all(x['external_component_62']['version']=='2' for x in after),'Revision did not propagate');w.require(all(x['geometry_token']!=y['geometry_token'] for x,y in zip(before,after)),'Revision geometry unchanged');loaded=undo_reopen(s,before,after,path);w.require(all(x['external_component_62']['version']=='2' for x in loaded),'Revision lost on reopen')

def multi(s):
    s.menu('Create','Extrude multiple sketch loops...');s.accept('Multi-loop sketch solid');s.accept('Multi-loop sketch solid',[10]);s.msg('Multi-loop sketch solid','Create reviewed independent solid','Apply');path,parts=s.save_scene('multiloop',1);s.reopen(path);_,loaded=s.save_scene('loaded',1);unchanged(parts,loaded)

def pattern(s,rigid=False):
    s.box((20,10,5));_,before=s.save_scene('base',1);s.select(before[0]);action='Reviewed rigid placement pattern...' if rigid else 'Pattern solid at explicit translations...';title='Reviewed rigid placement pattern' if rigid else 'Explicit solid translation pattern';review='Review rigid pattern' if rigid else 'Review explicit pattern';s.menu('Create',action);s.multiline(title,'0,0,0\n0,0,1\n45,100,0,0\n90,0,100,0' if rigid else '100,0,0\n0,100,0');s.msg(review,'2 new','Yes');path,after=s.save_scene('pattern',3);w.require(after[0]['id']==before[0]['id'] and after[0]['geometry_token']==before[0]['geometry_token'],'Source changed');s.select(after[0]);s.menu('Create',action);s.multiline(title,'0,0,0\n0,0,1\n0,1,0,0' if rigid else '1,0,0');s.msg('Rigid pattern' if rigid else 'Explicit pattern','overlap' if rigid else 'interfere');_,reject=s.save_scene('rejected',3);unchanged(after,reject);undo_reopen(s,before,after,path)

def profile(s,tracked=False):
    s.box();_,before=s.save_scene('source',1);s.top_face();s.menu('Create','Extrude selected planar face as solid...');s.accept('Extrude selected planar face',[0,0,5]);d=s.dialog('Profile solid | result operation');
    if tracked:s.control(d,aid='S61TrackProfile',types={'CheckBox'}).click_input()
    s.close_dialog(d,'OK');s.msg('Preview profile solid','volume 12000','Apply');s.body_mode();path,after=s.save_scene('extruded',2);w.require(after[0]['geometry_token']==before[0]['geometry_token'],'Extrusion altered source');
    if tracked:
        w.require(bool(after[1].get('profile_feature_61')),'Tracked feature missing');s.select(after[1]);s.menu('Create','Edit tracked profile definition...');d=s.dialog('Edit tracked profile definition');cs=s.fields(d);w.require(len(cs)==1,'Tracked recipe control unavailable');raw=next((v for v in old.values(cs[0]) if v.strip().startswith('{')),None);w.require(raw is not None,'Recipe not observable');recipe=json.loads(raw);recipe['parameters'][2]=7;s.multiline('Edit tracked profile definition',json.dumps(recipe));s.msg('Review tracked profile edit','volume 16800','Apply');path,edited=s.save_scene('edited',2);w.require(edited[1]['id']==after[1]['id'] and edited[1]['geometry_token']!=after[1]['geometry_token'] and edited[1].get('profile_feature_61'),'Tracked edit not retained');undo_reopen(s,after,edited,path)
    else:
        s.menu('Create','Save last reviewed profile recipe...');p=s.folder/'profile.json';s.file('Save exact-revision profile recipe',p,'Save');w.wait_for(p.is_file,'profile recipe');w.require(read(p)['schema']=='cad-profile-recipe-60-v1','Recipe schema');s.reopen(path);s.menu('Create','Preview saved profile recipe...');s.file('Preview exact-revision profile recipe',p);s.msg('Preview profile solid','volume 12000','Cancel');_,loaded=s.save_scene('cancelled',2);unchanged(after,loaded)

def revolve(s):
    s.box();_,before=s.save_scene('source',1);s.top_face();s.menu('Create','Revolve selected planar face...');s.accept('Revolve planar profile | axis and angle',[0,-10,10,1,0,0,180]);s.accept('Profile solid | result operation');s.msg('Preview profile solid','Create one separate solid','Apply');s.body_mode();path,after=s.save_scene('revolved',2);w.require(after[0]['id']==before[0]['id'] and after[0]['geometry_token']==before[0]['geometry_token'],'Source changed');undo_reopen(s,before,after,path)

def fasteners(s,styled=True):
    s.box();_,before=s.save_scene('source',1);s.top_face();
    if styled:
        s.menu('Create','Blind fasteners on trimmed face...');s.multiline('Blind fastener batch','10,10,10,4,5,1,8,2\n40,20,10,4,5,2,8,90');s.accept('Blind fastener batch',[1]);s.msg('Review blind fasteners','Body identity is retained','Apply')
    else:
        s.menu('Create','Batch drill selected planar face...');s.multiline('Face-normal hole batch','10,10,10\n40,20,10');
        for v in (6,5,1):s.accept('Face hole batch',[v]);
        s.msg('Face hole batch','Through all','No');s.msg('Review face-normal hole batch','Apply 2 holes','Apply')
    s.body_mode();path,after=s.save_scene('machined',1);w.require(after[0]['id']==before[0]['id'] and after[0]['geometry_token']!=before[0]['geometry_token'],'Hole batch did not modify source');undo_reopen(s,before,after,path)

def flange(s):
    s.box();_,before=s.save_scene('source',1);s.top_face();s.menu('Create','Fold sheet from face boundary edge...');s.choice('Edge flange');
    for v in (1.5,2,15,90):s.accept('Edge flange',[v]);
    s.msg('Review detached edge flange','Creates a separate sheet solid','Apply');s.body_mode();path,after=s.save_scene('flange',2);w.require(after[0]['geometry_token']==before[0]['geometry_token'],'Blank source changed');undo_reopen(s,before,after,path)

def planar(s,kind):
    s.box();_,before=s.save_scene('source',1);s.top_face();s.menu('Inspect','Planar contour and bend worksheet...');s.choice('Planar engineering worksheet',{'contour':0,'bend':1,'pocket':2}[kind]);s.accept('Planar engineering inputs');
    if kind=='bend':s.msg('Unissued bend band','Bend allowance: 3.1337 mm')
    else:
        s.msg('Unissued nominal machining path','moves','Yes');p=s.folder/(kind+'.csv');s.file('Export nominal machining path',p,'Save');w.wait_for(p.is_file,'CSV exported');rows=list(csv.DictReader(p.open(encoding='utf-8-sig')));w.require(len(rows)>10,'Missing machining path');old.neutral_csv(p,len(rows),3,'convex');
    s.body_mode();_,after=s.save_scene('unchanged',1);unchanged(before,after)

def drawing(s):
    both=old.component_fixture(s);s.select(both[1]);s.menu('File','Export orthographic drawing SVG...');
    for title in ('Drawing projection','Drawing sheet','Drawing auxiliary view','General drawing notes','Drawing title block'):s.accept(title)
    p=s.folder/'drawing.svg';s.file('Export orthographic drawing SVG',p,'Save');w.wait_for(p.is_file,'drawing exported');_,drawn=s.save_scene('drawn',2);s.select(drawn[0]);s.menu('Modify','Uniform scale (world origin)...');s.accept('Uniform scale about world origin',[2]);s.select(drawn[0]);s.menu('Assembly','Review reusable component update...');s.msg('Reviewed component update','1 target occurrences','Yes');_,stale=s.save_scene('stale',2);s.menu('File','Review drawing source batch...');d=s.dialog('Review drawing source batch');s.button(d,'Select affected sheets');s.report(d,'1 affected sheets selected');s.button(d,'Inspect each selected sheet');t=s.report(d,'UNISSUED independent diagnostics');p=s.export(d,'Export diagnostics...','Export unissued drawing diagnostics','drawing.txt');w.require('UNISSUED independent diagnostics' in p.read_text(encoding='utf-8-sig'),'Missing diagnostics');s.control(d,'Also review and repair stale witnessed edge dimensions',types={'CheckBox'}).click_input();w.require(not s.button_obj(d,'Export diagnostics...').is_enabled(),'Stale export enabled');s.close_dialog(d);_,after=s.save_scene('unchanged',2);unchanged(stale,after);w.require(after[1]['drawing_settings']==stale[1]['drawing_settings'],'Diagnostic changed sheet')


def viewport(s,view,mode):
    s.menu('View',view);s.menu('View','Fit all');s.menu('Select',mode);vp=s.control(s.main,aid='CadViewport');r=vp.rectangle();w.require(r.width()>150 and r.height()>150,'Viewport too small');return vp

def rectangle_bounds(vp):
    """Infer a single fitted rectangular silhouette from actual viewport pixels.
    Fail closed on nonrectangular / ambiguous input. Pixel mapping is not an engineering assertion.
    """
    im=vp.capture_as_image().convert('RGB');W,H=im.size;r=vp.rectangle();pix=im.load();x,y=W//2,H//2
    # Sample slightly off the centre axes (OCCT may draw a crosshair at centre).
    sample=(x+max(3,W//50),y+max(3,H//50));ref=pix[sample]
    def match(a,b):return sum(abs(k-l) for k,l in zip(a,b))<=30
    def run(coords):
        same=[i for i,p in enumerate(coords) if match(pix[p],ref)]
        if not same:raise w.Blocked('No rectangular face colour in viewport')
        return min(same),max(same)
    a,b=run([(i,sample[1]) for i in range(W)]);c,d=run([(sample[0],i) for i in range(H)])
    if not (W*.02<a<b<W*.98 and H*.02<c<d<H*.98 and b-a>40 and d-c>20):raise w.Blocked('Unable to isolate the fitted rectangular silhouette')
    # Convert captured image coordinates to actual UIA client click coordinates.
    return (round(a*r.width()/W),round(c*r.height()/H),round(b*r.width()/W),round(d*r.height()/H))

def boundary(s):
    s.box();_,before=s.save_scene('source',1);vp=viewport(s,'Top','Edges (inspection)');a,c,b,d=rectangle_bounds(vp);s.record_text('edge_rectangle',json.dumps([a,c,b,d]));pts=[((a+b)//2,c),(b,(c+d)//2),((a+b)//2,d),(a,(c+d)//2)]
    for i,pt in enumerate(pts):vp.click_input(coords=pt,key_down='control' if i else '')
    s.capture('selected_boundary');s.menu('Create','Fill selected edge boundary...');s.msg('Boundary patch','Create a detached positional-continuity surface patch','Yes');s.body_mode();path,after=s.save_scene('patch',2);w.require(after[1].get('body_type')=='surface' and after[0]['geometry_token']==before[0]['geometry_token'],'Expected detached surface');undo_reopen(s,before,after,path)

def loft(s):
    s.box((20,10,5));_,first=s.save_scene('first',1);s.box((20,10,10));_,both=s.save_scene('both',2);s.select(both[1]);s.menu('Modify','Move (offset)...');s.accept('Translate (relative offset)',[25,0,10]);_,before=s.save_scene('sections',2)
    vp=viewport(s,'Top','Faces (inspection)');r=vp.rectangle();# fit centre is midway between two equal section widths; left and right interior points.
    vp.click_input(coords=(round(r.width()*.27),r.height()//2));vp.click_input(coords=(round(r.width()*.73),r.height()//2),key_down='control');s.capture('loft_sections');s.menu('Create','Loft selected section faces as solid...');s.accept('Solid loft | section order');s.accept('Profile solid | result operation');s.msg('Preview profile solid','Create one separate solid','Apply');s.body_mode();path,after=s.save_scene('loft',3);w.require(all(x['geometry_token']==y['geometry_token'] for x,y in zip(before,after)),'Loft changed source geometry');undo_reopen(s,before,after,path)

def sweep(s):
    s.box((20,10,15));_,before=s.save_scene('source',1);s.top_face();s.menu('Create','Capture sweep profile face...');vp=viewport(s,'Front','Edges (inspection)');a,c,b,d=rectangle_bounds(vp);vp.click_input(coords=(a,(c+d)//2));s.capture('selected_path');s.menu('Create','Sweep captured profile along edges...');p=s.dialog('Profile sweep | path order');s.close_dialog(p,'OK');s.accept('Profile solid | result operation')
    # Edge orientation is kernel-dependent. If the explicit start-plane rejection occurs, reverse the same selected path and retry.
    def outcome():
        for title in ('Preview profile solid','Profile solid'):
            rows=w.matching_windows(w.native_windows(s.proc.pid),title)
            if rows:return title
    title=w.wait_for(outcome,'sweep preview or start-plane rejection',90)
    if title=='Profile solid':
        s.msg(title,'Path start must lie in the profile plane');s.menu('Create','Sweep captured profile along edges...');p=s.dialog('Profile sweep | path order');s.control(p,aid='S54ReversePath',types={'CheckBox'}).click_input();s.close_dialog(p,'OK');s.accept('Profile solid | result operation')
    s.msg('Preview profile solid','volume 3000','Apply');s.body_mode();path,after=s.save_scene('swept',2);w.require(after[0]['geometry_token']==before[0]['geometry_token'],'Sweep changed source');undo_reopen(s,before,after,path)

def bool_result(s,mode,replace=False):
    s.box();_,before=s.save_scene('source',1);s.top_face();s.menu('Create','Extrude selected planar face as solid...');s.accept('Extrude selected planar face',[0,0,5 if mode==1 else -5]);d=s.dialog('Profile solid | result operation');c=s.control(d,aid='S54ResultMode',types={'ComboBox'});c.set_focus();s.keyboard.send_keys('{HOME}'+'{DOWN}'*mode)
    expected={1:'Join as separate copy',2:'Cut as separate copy',3:'Intersect as separate copy'}[mode];w.wait_for(lambda:any(expected==v.strip() for v in old.values(c)),'Boolean mode readback',8)
    if replace:s.control(d,aid='S55ReplaceTarget',types={'CheckBox'}).click_input()
    s.close_dialog(d,'OK');s.msg('Preview profile solid','volume '+('36000' if mode==1 else '12000'),'Apply');s.body_mode();path,after=s.save_scene('boolean',1 if replace else 2)
    if replace:w.require(after[0]['id']==before[0]['id'] and after[0]['geometry_token']!=before[0]['geometry_token'],'In-place operation lost identity or did not update')
    else:w.require(after[0]['geometry_token']==before[0]['geometry_token'],'Separate Boolean mutated target')
    undo_reopen(s,before,after,path)

def folder_picker(s,title,path,parent=None):
    # Native folder chooser has a distinct label, but the same owner and ID=1 confirmation contract.
    from owner_window import owned_match
    parent=s.main if parent is None else parent
    row=w.wait_for(lambda:owned_match(w.native_windows(s.proc.pid),title,s.hwnd(parent),native_file=True),title,45)
    d=s.desktop.window(handle=row['handle']).wrapper_object();w.require(s.hwnd(d)==row['handle'],'Folder chooser identity mismatch')
    def field():
        cs=[c for c in s.controls(d) if c.is_visible() and c.is_enabled() and c.element_info.control_type=='Edit' and w.normalize(c.element_info.name or '') in ('folder:','folder','file name:','file name')]
        if len(cs)>1:raise w.Blocked('Ambiguous folder entry')
        return cs[0] if cs else None
    c=w.wait_for(field,'native folder entry');s.set_value(c,str(path));b=w.wait_for(lambda:w.select_file_control(s.controls(d),'confirm','Select Folder'),'Select Folder ID 1');b.iface_invoke.Invoke();w.wait_for(lambda:not any(x['handle']==row['handle'] for x in w.native_windows(s.proc.pid)),'folder dialog closed',45)

def library(s,configured=False):
    if configured:
        s.menu('Create','Constrained rectangle + editable extrusion...');s.accept('Constrained rectangle extrusion',[40,30,20]);_,base=s.save_scene('base',1);s.select(base[0]);s.menu('Edit','Design configurations and variants...');d=s.dialog('CAD configuration study · explicit dimensional expressions');cs=s.fields(d);w.require(len(cs)==1,'Editable configuration field unavailable');c=cs[0];text='Wide: width=55 mm; height=30 mm; depth=20 mm';s.set_value(c,text);s.button(d,'Save presets in project');s.report(d,'Saved 1 named configuration(s)');s.close_dialog(d);p,parts=publish(s,'configured','1');w.require(bool(parts[0].get('design_configurations')),'Preset not stored')
    else:p,parts=publish(s,'original','1',(20,10,5))
    lib=s.folder/'library';lib.mkdir();digest=w.sha(p);s.sharing('Import trusted package into library...');s.file('Import trusted model into library',p);s.msg('Review library import','Payload checksum verified','Yes');folder_picker(s,'Choose destination model library',lib);dest=lib/p.name;w.wait_for(dest.is_file,'library package copied');w.require(w.sha(dest)==digest,'Imported bytes changed');s.sharing('Browse local model library...');d=s.dialog('Reusable model library');item=s.control(d,p.name,types={'ListItem','DataItem'});item.click_input();s.button(d,'Inspect metadata');s.report(d,'SHA-256 verified');
    if configured:
        s.close_dialog(d,'Extract configured copy...');s.msg('Review shared configuration','configured independent copy','Yes');s.accept('Choose shared design configuration');s.msg('Save configured model copy','Rebuilt and reopened','Yes');out=s.folder/'configured_copy.cadscene';s.file('Save configured editable project',out,'Save');w.wait_for(out.is_file,'configured copy');copy=w.scene(out,1);w.require(copy[0]['active_design_configuration']=='Wide','Wrong preset extracted');w.require(copy[0]['parametric_definition']['parameters']['width']==55,'Wrong extracted width');w.require(w.sha(p)==digest,'Original package mutated')
    else:s.close_dialog(d)
    _,after=s.save_scene('unchanged',1);unchanged(parts,after)

def recipe_fixture(s,name,expected,negative=None):
    import shutil
    from fixtures65 import validate
    verification=s.exe.parent.parent/'verification';folder=verification/'ui_fixtures'
    validate(folder,verification/'fixture_index.json',s.gate['fixtureIndexSha256'])
    scene=s.folder/(name+'.cadscene');recipe=s.folder/(name+'.json');shutil.copyfile(folder/scene.name,scene);shutil.copyfile(folder/recipe.name,recipe)
    s.reopen(scene);_,before=s.save_scene('fixture_before',2)
    def open_recipe(path):
        s.menu('Create','Preview saved profile recipe...');s.file('Preview exact-revision profile recipe',path)
    if negative:
        altered=read(recipe)
        if name=='closed_sweep':altered['closed']=False
        else:altered['loops']=[[1,1],[1,2]]
        invalid=s.folder/'invalid_recipe.json';invalid.write_text(json.dumps(altered),encoding='utf-8');open_recipe(invalid);s.msg('Profile solid' if name=='closed_sweep' else 'Profile recipe',negative);_,rejected=s.save_scene('rejected',2);unchanged(before,rejected)
    open_recipe(recipe);d=s.dialog('Preview profile solid');report=s.report(d,'volume ');m=re.search(r'volume ([0-9.eE+-]+) mm',report);w.require(m and old.near(float(m.group(1)),expected,.001),'Reviewed fixture volume differs from analytic value');s.close_dialog(d,'Apply');path,after=s.save_scene('fixture_result',3);w.require(all(x['geometry_token']==y['geometry_token'] for x,y in zip(before,after)),'Recipe changed source geometry');undo_reopen(s,before,after,path)

CASES={'D52_contour':contour,'D52_configuration':config,'D52_root_limits':motion,'D52_60_drawing':drawing,'D53_package_roundtrip':packages,'D54_revision_conflict':conflict,'D53_56_profile_recipe':profile,'D54_revolve':revolve,'D57_multiloop':multi,'D58_hole_batch':lambda s:fasteners(s,False),'D58_translation_pattern':pattern,'D59_bend_band':lambda s:planar(s,'bend'),'D60_selected_contour':lambda s:planar(s,'contour'),'D61_tracked_profile':lambda s:profile(s,True),'D62_external_revision':external,'D63_fasteners':fasteners,'D63_flange':flange,'D63_convex_pocket':lambda s:planar(s,'pocket'),'D64_project_motion':lambda s:motion(s,True),'D64_rigid_pattern':lambda s:pattern(s,True),'D53_54_library_import':library,'D55_configured_extract':lambda s:library(s,True),'D53_loft':loft,'D54_straight_sweep':sweep,'D54_join_copy':lambda s:bool_result(s,1),'D54_intersect_copy':lambda s:bool_result(s,3),'D55_inplace_cut':lambda s:bool_result(s,2,True),'D64_boundary_patch':lambda s:hf1.boundary_isolated(sys.modules[__name__],s),'D55_hollow_loft_recipe':lambda s:recipe_fixture(s,'hollow_loft',2070*math.pi),'D55_closed_sweep_recipe':lambda s:recipe_fixture(s,'closed_sweep',160*math.pi**2,'closed single edge needs explicit closed-path approval'),'D56_two_bore_loft_recipe':lambda s:recipe_fixture(s,'two_bore_loft',20*217*math.pi,'Invalid inner-loop permutation')}
SMOKE=('D52_contour','D57_multiloop','D53_package_roundtrip','D64_rigid_pattern')

def gate(path,source):
    data,exe=old.gate(path,source);w.require(data.get('sprint')==65,'Sprint 65 gate required');w.require(data['executableSha256']!='04d194dafb4b91e76865b8ffc622beea9684c8c335f085f7f943827a02cb9ea2','Protected HF2 executable');
    from verify_native65 import verify
    verify(source/'CMakeLists.txt',path.parent/'03_DISCOVERY.log',path.parent/'ctest.xml')
    from fixtures65 import validate
    validate(path.parent/'ui_fixtures',path.parent/'fixture_index.json',data['fixtureIndexSha256']);return data,exe

def main(scope="S52–64 scoped UI candidates only",runner_path=None):
    ap=argparse.ArgumentParser();ap.add_argument('--plan-only',action='store_true');group=ap.add_mutually_exclusive_group();group.add_argument('--smoke',action='store_true');group.add_argument('--remaining',action='store_true');group.add_argument('--only',nargs='+',choices=CASES);ap.add_argument('--source',type=Path,default=ROOT);ap.add_argument('--gate',type=Path);ap.add_argument('--output',type=Path);ap.add_argument('--allow-active-desktop',action='store_true');a=ap.parse_args();selected=a.only or list(SMOKE if a.smoke else (k for k in CASES if k not in SMOKE) if a.remaining else CASES);w.require(len(selected)==len(set(selected)),'Duplicate case ID')
    if a.plan_only:print(json.dumps({'delta_only':True,'selected':selected,'native_ui_run':False},indent=2));return 0
    if os.name!='nt' or not a.allow_active_desktop or not a.gate or not a.output:ap.error('Windows active desktop, fresh --gate and fresh --output required')
    hf1.install_viewport(sys.modules[__name__])
    w.require(a.source.resolve()==ROOT,'Runner must belong to the source being tested');subprocess.run([sys.executable,'-B',str(a.source/'VERIFY_SOURCE.py')],check=True);data,exe=gate(a.gate,a.source)
    # Do not interfere with an existing user CAD session.
    check=subprocess.run(['powershell.exe','-NoProfile','-Command',"if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { exit 3 }"],capture_output=True)
    w.require(check.returncode==0,'Close existing CADWorkbench processes before delta QA')
    out=a.output.resolve();w.require(not out.is_relative_to(a.source.resolve()),'Keep evidence outside source');out.mkdir(parents=True,exist_ok=False);(out/'native_gate.json').write_text(json.dumps(data,indent=2),encoding='utf-8');results=[]
    for ident in selected:
        folder=out/ident;folder.mkdir();s=Session(exe,data,folder);print('START',ident,flush=True);started=time.monotonic();status='BLOCKED';detail='Unknown'
        try:
            gate(a.gate,a.source);s.start();CASES[ident](s);s.capture('final');status='PASS';detail='Explicit scoped delta assertions passed'
        except w.Failed as e:status='FAIL';detail=str(e)
        except Exception as e:detail=str(e);(folder/'traceback.txt').write_text(traceback.format_exc(),encoding='utf-8')
        finally:
            if status!='PASS':
                try:s.dump_diagnostics()
                except Exception:pass
                try:
                    rows=w.native_windows(s.proc.pid); visible=[r for r in rows if r.get('owner') and r.get('title')];
                    for i,row in enumerate(visible):s.capture('blocker_dialog_'+str(i),s.desktop.window(handle=row['handle']).wrapper_object())
                    s.capture('blocker_main',s.main)
                except Exception:pass
            s.close()
        results.append({'id':ident,'status':status,'detail':detail,'elapsed_s':round(time.monotonic()-started,3)});print(status,ident,detail,flush=True)
    gate(a.gate,a.source);report={'schema':'cad-delta65-candidate-v1','sourceManifestSha256':data['sourceManifestSha256'],'executableSha256':data['executableSha256'],'selected':selected,'results':results,'counts':dict(collections.Counter(r['status'] for r in results)),'formal_approval':False,'runnerSha256':w.sha(runner_path or Path(__file__)),'coverage_complete':False,'scope':scope,'planned_inventory':list(CASES)};(out/'report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    with zipfile.ZipFile(str(out)+'.zip','x',compression=zipfile.ZIP_DEFLATED) as z:
        for p in out.rglob('*'):
            if p.is_file() and 'profile' not in p.relative_to(out).parts:z.write(p,p.relative_to(out.parent))
    print('Upload',str(out)+'.zip');return 0 if all(r['status']=='PASS' for r in results) else 3
if __name__=='__main__':raise SystemExit(main())
