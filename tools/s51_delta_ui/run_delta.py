#!/usr/bin/env python3
"""Windows-only delta acceptance candidate for S45–50, never the historical UI suites.
No Windows run until Sprint 51 fresh native gate. No formal acceptance promotion.
"""
import argparse, collections, csv, json, math, os, re, subprocess, sys, time, traceback, zipfile
from pathlib import Path
import windows_base as w
from owner_window import owned_match

ROOT=Path(__file__).resolve().parents[2]

def near(a,b,tol=1e-5):return math.isfinite(float(a)) and abs(float(a)-b)<=tol

def values(c):
    result=[]
    for f in (lambda:c.iface_value.CurrentValue,lambda:c.iface_range_value.CurrentValue,lambda:c.iface_text.DocumentRange.GetText(-1),lambda:c.get_value(),lambda:c.window_text()):
        try:
            v=f()
            if isinstance(v,(str,int,float)):result.append(str(v))
        except Exception:pass
    return result

def numeric(c,n):
    for v in values(c):
        m=re.fullmatch(r'\s*([+-]?\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\s*(?:mm|deg|°|s)?\s*',v)
        if m and near(m[1],float(n)):return True
    return False

def unique(rows):
    out=[]
    for c in rows:
        if not any(c.element_info==x.element_info for x in out):out.append(c)
    return out

class Delta(w.Session):
    def controls(self,parent):
        return unique([c for c in super().controls(parent) if int(c.element_info.process_id)==self.proc.pid])
    def hwnd(self,d):
        h=int(d.element_info.handle or 0)
        if not h or int(d.element_info.process_id)!=self.proc.pid:raise w.Blocked('No owned HWND for window')
        return h
    def dialog(self,title,timeout=60,parent=None,exclude=()):
        parent=self.main if parent is None else parent
        h=self.hwnd(parent)
        def find():
            row=owned_match(w.native_windows(self.proc.pid),title,h,exclude=exclude)
            if row:
                obj=self.desktop.window(handle=row['handle']).wrapper_object()
                if self.hwnd(obj)!=row['handle']:raise w.Blocked('Resolved different HWND')
                return obj
        d=w.wait_for(find,'owned '+title,timeout);self.log_windows('found '+title);return d
    def file_dialog(self,title,path,button,parent=None):
        parent=self.main if parent is None else parent
        row=w.wait_for(lambda:owned_match(w.native_windows(self.proc.pid),title,self.hwnd(parent),native_file=True),title+' owner and class',60)
        self.log_windows('file dialog parent verified '+str(row['handle']))
        super().file_dialog(title,path,button,expected_hwnd=row['handle'])
    def menu(self,menu,action):
        self.main.set_focus();self.control(self.main,menu,types={'MenuItem','MenuBar'}).click_input()
        def find():
            found=unique([c for x in self.windows() for c in self.controls(x) if c.element_info.control_type=='MenuItem' and c.is_visible() and w.normalize(c.element_info.name)==w.normalize(action)])
            if len(found)>1:raise w.Blocked('Ambiguous menu '+action)
            return found[0] if found else None
        c=w.wait_for(find,menu+' > '+action,15);w.require(c.is_enabled(),'Action disabled: '+action);c.click_input()
    def button_obj(self,d,name):
        def find():
            rows=[c for c in self.controls(d) if c.element_info.control_type=='Button' and c.is_visible() and w.normalize(c.element_info.name or '')==w.normalize(name)]
            if w.normalize(name)=='close':rows=[c for c in rows if 'QPushButton' in (c.element_info.automation_id or '')]
            if len(rows)>1:raise w.Blocked('Ambiguous content button '+name)
            return rows[0] if rows else None
        return w.wait_for(find,'button '+name,20)
    def button(self,d,name):
        self.hwnd(d);c=self.button_obj(d,name);w.require(c.is_enabled(),'Disabled '+name);self.capture(f'action_{len(self.evidence):03d}',d);c.click_input()
    def close_dialog(self,d,name='Close'):
        h=self.hwnd(d);self.button(d,name);w.wait_for(lambda:not any(r['handle']==h for r in w.native_windows(self.proc.pid)),'old HWND closed',60)
    def accept(self,title,fields=(),button='OK',parent=None):
        d=self.dialog(title,parent=parent)
        if fields:
            cs=[]
            for c in self.controls(d):
                if not c.is_visible() or not c.is_enabled() or c.element_info.control_type not in ('Edit','Spinner'):continue
                if c.element_info.control_type=='Spinner' and any(k.element_info.control_type=='Edit' and k.is_visible() for k in c.descendants()):continue
                try:
                    if c.iface_value.CurrentIsReadOnly:continue
                except Exception:pass
                cs.append(c)
            cs=sorted(unique(cs),key=lambda c:(c.rectangle().top,c.rectangle().left))
            if len(cs)!=len(fields):raise w.Blocked(f'{title}: expected {len(fields)} fields, found {len(cs)}')
            for c,v in zip(cs,fields):self.set_value(c,v)
            if not all(self.matches(c,v) for c,v in zip(cs,fields)):raise w.Blocked('Field changed before confirmation')
        self.close_dialog(d,button)
    def matches(self,c,v):return numeric(c,v) if isinstance(v,(int,float)) else any(x.strip()==v for x in values(c))
    def set_value(self,c,v):
        if isinstance(v,(int,float)):
            try:c.iface_range_value.SetValue(float(v))
            except Exception:pass
        if not self.matches(c,v):
            try:c.set_edit_text(str(v))
            except Exception:pass
        if not self.matches(c,v):
            c.set_focus();self.keyboard.send_keys('^a');self.keyboard.send_keys(''.join('{'+x+'}' if x in '+^%~(){}' else x for x in str(v)),with_spaces=True)
        w.wait_for(lambda:self.matches(c,v),'value readback '+str(v),8)
        self.record_text('input_'+str(len(self.evidence)),json.dumps({'expected':v,'observed':values(c)}))
    def named_number(self,d,name,v):
        candidates=[c for c in self.controls(d) if c.is_visible() and c.is_enabled() and c.element_info.control_type in ('Edit','Spinner') and (w.normalize(c.element_info.name or '')==w.normalize(name) or (c.element_info.automation_id or '').split('.')[-1]==name)]
        if len(candidates)>1:
            candidates=[c for c in candidates if c.element_info.control_type=='Edit']
        if len(candidates)!=1:raise w.Blocked('Named numeric control not unique: '+name)
        self.set_value(candidates[0],v)
    def report(self,d,fragment):
        def get():
            txt='\n'.join(dict.fromkeys(v for c in self.controls(d) if c.is_visible() and c.element_info.control_type in ('Text','Edit','Document') for v in values(c)))
            return txt if fragment in txt else None
        text=w.wait_for(get,'report '+fragment,180);self.record_text('report_'+str(len(self.evidence)),text);return text
    def export(self,d,button,title,name):
        p=self.folder/name;w.require(not p.exists(),'Evidence output already exists');self.button(d,button);self.file_dialog(title,p,'Save',parent=d);w.wait_for(lambda:p.is_file() and p.stat().st_size>0,'exported '+name,60);return p
    def save_scene(self,name,count,movable=None,receipt=None):
        return self.save(name,count,movable,receipt,as_new=True)
    def reopen(self,p):
        self.menu('File','New');w.wait_for(lambda:any('untitled' in w.normalize(x['title']) for x in w.native_windows(self.proc.pid)),'new document',30)
        self.menu('File','Open...');self.file_dialog('Open CAD scene',p,'Open');w.wait_for(lambda:any(x['title'].casefold().endswith(' - '+p.name.casefold()) for x in w.native_windows(self.proc.pid)),'reopened scene',60)
    def select(self,p):self.select_first_body(p.get('component_name') or p['name'],p.get('occurrence_id') or None)


def joints(parts):return [p for p in parts if (p.get('assembly_joint') or {}).get('type') in ('Revolute','Prismatic')]
def joint(p):return p['assembly_joint']
def rotary(p):return joint(p)['type']=='Revolute'
def coord(p):return joint(p)['angle_degrees' if rotary(p) else 'translation_mm']
def bounds(p):return (joint(p)['minimum_degrees' if rotary(p) else 'minimum_mm'],joint(p)['maximum_degrees' if rotary(p) else 'maximum_mm'])
def keys(p):return joint(p)['motion_keyframes']
def identities(parts):return {p['id']:(p.get('occurrence_id'),p.get('component_definition_id'),(p.get('assembly_joint') or {}).get('parent_body_id')) for p in parts}
def snapshot(parts):return {p['id']:(p.get('geometry_token'),p.get('assembly_joint'),p.get('placement_x'),p.get('placement_y'),p.get('placement_z')) for p in parts}

def frame(s):
    s.menu('Assembly','Create conveyor support frame and size drive...');d=s.dialog('Conveyor engineering | support frame and drive');s.button(d,'Calculate and validate solids');text=s.report(d,'14 new solid members');w.require('14240.000 mm total cut length' in text and 'time: 5.250 s' in text,'Frame/drive analytical outputs differ')
    p=s.export(d,'Export review TXT...','Export conveyor review','frame-review.txt');w.require('14240.000 mm' in p.read_text(encoding='utf-8-sig'),'Export differs from review')
    s.close_dialog(d,'Create reviewed frame');r=s.dialog('Conveyor support frame created',180);s.close_dialog(r,'OK');p,parts=s.save_scene('frame',14,0,'frame_member_recipe_41');w.require(all(x.get('frame_member_recipe_41') for x in parts),'Missing frame receipt');s.reopen(p);_,loaded=s.save_scene('frame_reopened',14,0,'frame_member_recipe_41');w.require(snapshot(parts)==snapshot(loaded),'Frame changed after reopen')

def conveyor(s):
    s.menu('Assembly','Create indexed belt conveyor...');d=s.dialog('Indexed belt conveyor | geometry and motion');s.button(d,'Validate geometry and motion');text=s.report(d,'22 solids');w.require('straight index 600.000 mm' in text and 'analytic duration 2.449 s' in text,'Conveyor report differs')
    p=s.export(d,'Export motion CSV...','Export unissued nominal motion','conveyor-motion.csv');rows=list(csv.DictReader(p.open(encoding='utf-8-sig')));w.require(len(rows)>=3 and near(rows[-1]['workpiece_x_mm'],600) and near(rows[-1]['drive_roller_deg'],600/50*180/math.pi) and all(r['status']=='UNISSUED_NOMINAL' and near(r['tail_roller_deg'],float(r['drive_roller_deg'])) for r in rows),'Conveyor motion CSV differs')
    s.close_dialog(d,'Create reviewed conveyor');r=s.dialog('Indexed conveyor created',180);s.close_dialog(r,'OK');path,parts=s.save_scene('conveyor',22,3,'frame_member_recipe_41');w.require(sum(bool(x.get('frame_member_recipe_41')) for x in parts)==14,'Frame receipts missing');w.require(all(near(keys(p)[-1]['value'],600/50*180/math.pi if rotary(p) else 600) for p in joints(parts)),'Saved tracks differ from CSV');return path,parts,rows

def conveyor_reopen(s):
    path,parts,_=conveyor(s);s.reopen(path);_,after=s.save_scene('conveyor_reopened',22,3,'frame_member_recipe_41');w.require(identities(parts)==identities(after) and snapshot(parts)==snapshot(after),'Conveyor changed after reopening')

def whole_pose(s):
    _,parts,rows=conveyor(s);t=round(float(rows[-1]['time_s']),6);s.menu('Assembly','Review/apply whole-scene motion time...');s.accept('Review whole-scene pose',[t]);d=s.dialog('Review whole-scene sampled pose',180);s.report(d,'3 tracked joints');s.close_dialog(d,'Apply reviewed scene pose');p,after=s.save_scene('pose',22,3);w.require(identities(parts)==identities(after),'Pose changed identities');w.require(all(near(coord(p),keys(p)[-1]['value'],1e-3) for p in joints(after)),'Pose not applied to saved coordinates');s.menu('Edit','Undo');_,undo=s.save_scene('undo',22,3);w.require(all(near(coord(p),0) for p in joints(undo)),'Undo did not restore home');s.menu('Edit','Redo');_,redo=s.save_scene('redo',22,3);w.require(snapshot(redo)==snapshot(after),'Redo differs from target');s.reopen(p);_,reopened=s.save_scene('pose_reopened',22,3);w.require(snapshot(reopened)==snapshot(after),'Reopened pose differs')

def compose(s):
    # Existing robot creation is fixture setup, not a repeated test scenario.
    s.menu('Assembly','Create six-axis industrial robot...');d=s.dialog('Six-axis industrial robot');s.close_dialog(d,'Create checked robot');r=s.dialog('Industrial robot review',180);s.close_dialog(r,'OK');robot,source=s.save_scene('robot_source',25,6);digest=w.sha(robot);s.menu('File','New');w.wait_for(lambda:any('untitled' in w.normalize(x['title']) for x in w.native_windows(s.proc.pid)),'new empty scene',30)
    _,prior,_=conveyor(s);s.menu('Assembly','Insert independent assembly snapshot...');s.file_dialog('Insert independent assembly snapshot',robot,'Open');d=s.dialog('Insert assembly snapshot | placement review');s.button(d,'Review placement');s.report(d,'Snapshot insertion rejected:');w.require(not s.button_obj(d,'Insert reviewed module').is_enabled(),'Rejected insertion enabled')
    s.named_number(d,'S47ModuleX',4000);s.button(d,'Review placement');s.report(d,'25 solids');s.close_dialog(d,'Insert reviewed module');p,all_parts=s.save_scene('cell',47,9);w.require(w.sha(robot)==digest,'Original source changed');w.require(set(identities(prior))<=set(identities(all_parts)) and not set(identities(source))&set(identities(all_parts)),'Import identity remapping failed');w.require(sum(bool(x.get('frame_member_recipe_41')) for x in all_parts)==14,'Conveyor stock receipts lost');s.reopen(p);_,after=s.save_scene('cell_reopened',47,9);w.require(identities(all_parts)==identities(after),'Reopened identity differs')

def neutral_csv(path,expected,depth,kind):
    rows=list(csv.DictReader(path.open(encoding='utf-8-sig')));w.require(len(rows)==expected,'Unexpected neutral move count');prev=(0.,0.,10.);distance=0;lowest=0;plunges=0
    for r in rows:
        x,y,z,v=map(float,[r['x_mm'],r['y_mm'],r['z_mm'],r['rate_mm_min']]);w.require(all(math.isfinite(a) for a in (x,y,z,v)) and v>0 and r['status']=='UNISSUED_NOMINAL','Invalid/unlabelled move');move=r['move'];w.require(move in ('RAPID_XY','FEED_Z','RETRACT_Z','FEED_XY'),'Unknown move');w.require(-depth-1e-8<=z<=10,'Depth or clearance exceeded')
        if move=='RAPID_XY':w.require(prev[2]==z==10,'Unsafe XY rapid')
        if move=='FEED_Z':plunges+=1;w.require((x,y)==prev[:2] and z<0 and z<prev[2],'Invalid feed descent')
        if move=='RETRACT_Z':w.require((x,y)==prev[:2] and z==10,'Invalid retract')
        if move=='FEED_XY':w.require(z==prev[2] and z<0,'Invalid cutting traverse')
        if kind=='pocket':w.require(20<=x<=70 and 20<=y<=50,'Pocket centre escaped its allowed envelope')
        distance+=math.dist(prev,(x,y,z));lowest=min(lowest,z);prev=(x,y,z)
    w.require(plunges>0 and near(lowest,-depth) and prev[2]==10,'Missing required depth or final retract');return distance

def machining(s,kind):
    cfg={'drill':('Nominal drilling path planner...','Nominal drilling path planner','Validate nominal path','Export reviewed CSV...','Export unissued drilling review',28,8), 'face':('Nominal facing path planner...','Nominal facing path planner','Review path','Export unissued CSV...','Export unissued facing path',40,1), 'pocket':('Nominal pocket path planner...','Nominal pocket path planner','Review pocket path','Export unissued CSV...','Export unissued pocket path',63,3)}[kind];action,title,review,export,save,n,depth=cfg
    s.menu('Inspect',action);d=s.dialog(title);w.require(not s.button_obj(d,export).is_enabled(),'Export enabled before review');s.button(d,review);text=s.report(d,f'{n} moves');p=s.export(d,export,save,kind+'.csv');distance=neutral_csv(p,n,depth,kind);w.require(f'{distance:.3f} mm travel' in text,'Reported and exported distance differ')
    if kind=='pocket':
        s.named_number(d,'Blind depth (mm)',10);w.require(not s.button_obj(d,export).is_enabled(),'Stale export still enabled');s.button(d,review);s.report(d,'Invalid blind interior pocket');w.require(not s.button_obj(d,export).is_enabled(),'Through-depth allowed')
    s.close_dialog(d)

def config(s):
    s.menu('Create','Constrained rectangle + editable extrusion...');s.accept('Constrained rectangle extrusion',[40,30,20]);_,base=s.save_scene('base',1);s.select(base[0]);s.menu('Edit','Engineering equation worksheet...');d=s.dialog('Engineering equation worksheet — coordinated revision');s.button(d,'Compare configurations...');child=s.dialog('Compare independent parameter configurations',parent=d);s.set_text(child,'Configuration values',None,'55\n65\n75');s.button(child,'Preview each geometry');s.report(child,'3 of 3 independent geometry previews succeeded');w.require(s.button_obj(child,'Load selected into worksheet').is_enabled(),'No successful preview selectable');s.close_dialog(child,'Load selected into worksheet');s.report(d,'Configuration loaded into worksheet');w.require(not s.button_obj(d,'Apply reviewed revision').is_enabled(),'Variant bypassed fresh parent review');s.button(d,'Preview actual geometry');w.wait_for(lambda:s.button_obj(d,'Apply reviewed revision').is_enabled(),'reviewed config apply',60);parent_handle=s.hwnd(d);s.button(d,'Apply reviewed revision');r=s.dialog('Apply equation worksheet',parent=d);s.close_dialog(r,'Yes');w.wait_for(lambda:not any(x['handle']==parent_handle for x in w.native_windows(s.proc.pid)),'worksheet closed',60);_,after=s.save_scene('variant',1);before=base[0]['parametric_definition']['parameters'];new=after[0]['parametric_definition']['parameters'];w.require(sum(before[k]!=new[k] for k in before)==1 and any(new[k]==55 and new[k]!=before[k] for k in before),'Selected configuration not applied');w.require(after[0]['id']==base[0]['id'],'Variant changed identity')

def linked_pose(s):
    _,parts,_=conveyor(s);js=joints(parts);linear=next(p for p in js if not rotary(p));rollers=[p for p in js if rotary(p)];ratio=180/(math.pi*50)
    inv=[{'id':p['id'],'occurrence':p['occurrence_id'],'type':joint(p)['type'],'minimum':bounds(p)[0],'maximum':bounds(p)[1]} for p in js]
    links=[{'leader':linear['id'],'follower':p['id'],'ratio':ratio,'leader_anchor':0,'follower_anchor':0} for p in rollers];recipe=s.folder/'absolute-input.json';recipe.write_text(json.dumps({'schema':'cad-absolute-links-49-v1','inventory':inv,'links':links}),encoding='utf-8')
    s.menu('Assembly','Review absolute-anchor motion links...');d=s.dialog('Review absolute-anchor motion links');s.button(d,'Load link recipe...');s.file_dialog('Load absolute link recipe',recipe,'Open',parent=d);s.report(d,'Recipe loaded against stable identities');s.button(d,'Review linked pose...');child=s.dialog('Review linked static target pose',parent=d);s.named_number(child,'Independent target coordinate',300);s.button(child,'Review target');text=s.report(child,'3 changed joints');w.require('Saved tracks unchanged' in text,'Linked review missing track invariant');s.close_dialog(child,'Apply reviewed target');p,after=s.save_scene('linked_pose',22,3);w.require(identities(parts)==identities(after),'Linked pose identities changed');old={q['id']:q for q in js};w.require(all(near(coord(q),300*ratio if rotary(q) else 300,1e-4) and keys(q)==keys(old[q['id']]) for q in joints(after)),'Incorrect linked coordinates or changed saved tracks');s.reopen(p);_,reopened=s.save_scene('linked_reopened',22,3);w.require(snapshot(after)==snapshot(reopened),'Linked pose persistence mismatch')

def schedule_recipe(s):
    _,parts,_=conveyor(s);js=joints(parts)
    inventory=[{'id':p['id'],'occurrence':p['occurrence_id'],'unit':'deg' if rotary(p) else 'mm','coordinate':coord(p),'minimum':bounds(p)[0],'maximum':bounds(p)[1],'keys':[[k['time_seconds'],k['value']] for k in keys(p)]} for p in js]
    # Retiming all axes together preserves the original relative motion.
    edits=[{'kind':'timing','joint':p['id'],'start':1,'scale':2} for p in js]
    authored={'schema':'cad-motion-recipe-48-v1','inventory':inventory,'edits':edits};recipe=s.folder/'timing-input.json';recipe.write_text(json.dumps(authored),encoding='utf-8')
    s.menu('Assembly','Coordinate saved scene motion...');d=s.dialog('Coordinate saved motion | multi-assembly schedule')
    w.require(not s.button_obj(d,'Save reviewed tracks').is_enabled(),'Unreviewed schedule can be saved')
    s.button(d,'Load motion recipe...');s.file_dialog('Load motion edit recipe',recipe,'Open',parent=d);s.report(d,'Recipe loaded into controls')
    s.button(d,'Review complete schedule');s.report(d,'UNISSUED coordinated whole-scene schedule: 3 saved tracks')
    output=s.export(d,'Save reviewed recipe...','Save reviewed edit recipe','timing-output.json');w.require(json.loads(output.read_text(encoding='utf-8-sig'))==authored,'Exported schedule recipe differs')
    s.close_dialog(d,'Save reviewed tracks');path,after=s.save_scene('retimed',22,3);old={p['id']:p for p in js}
    w.require(identities(parts)==identities(after),'Retime changed identities')
    for p in joints(after):
        orig=old[p['id']];w.require(near(coord(p),coord(orig)) and len(keys(p))==len(keys(orig)),'Retiming changed pose or key count')
        for a,b in zip(keys(p),keys(orig)):w.require(near(a['time_seconds'],1+2*(b['time_seconds']-keys(orig)[0]['time_seconds']),1e-5) and near(a['value'],b['value']),'Incorrect retimed key')
    s.menu('Assembly','Coordinate saved scene motion...');d=s.dialog('Coordinate saved motion | multi-assembly schedule');s.button(d,'Load motion recipe...');s.file_dialog('Load motion edit recipe',recipe,'Open',parent=d);warning=s.dialog('Motion recipe',parent=d);s.report(warning,'Recipe does not match the initial joint state');s.close_dialog(warning,'OK');w.require(not s.button_obj(d,'Save reviewed tracks').is_enabled(),'Stale recipe enabled commit');s.close_dialog(d);s.reopen(path);_,loaded=s.save_scene('retimed_reopened',22,3);w.require(snapshot(after)==snapshot(loaded),'Retimed scene changed on reopen')

def absolute_tracks(s):
    _,parts,_=conveyor(s);js=joints(parts);linear=next(p for p in js if not rotary(p));ratio=180/(math.pi*50)
    inv=[{'id':p['id'],'occurrence':p['occurrence_id'],'type':joint(p)['type'],'minimum':bounds(p)[0],'maximum':bounds(p)[1]} for p in js]
    links=[{'leader':linear['id'],'follower':p['id'],'ratio':ratio,'leader_anchor':0,'follower_anchor':0} for p in js if rotary(p)]
    authored={'schema':'cad-absolute-links-49-v1','inventory':inv,'links':links};recipe=s.folder/'links-input.json';recipe.write_text(json.dumps(authored),encoding='utf-8')
    s.menu('Assembly','Review absolute-anchor motion links...');d=s.dialog('Review absolute-anchor motion links');s.button(d,'Load link recipe...');s.file_dialog('Load absolute link recipe',recipe,'Open',parent=d);s.report(d,'Recipe loaded against stable identities');s.button(d,'Review all links');s.report(d,'UNISSUED coordinated whole-scene schedule: 3 saved tracks')
    output=s.export(d,'Save link recipe...','Save absolute link recipe','links-output.json');observed=json.loads(output.read_text(encoding='utf-8-sig'));w.require(observed['schema']==authored['schema'] and observed['inventory']==inv,'Recipe inventory changed');w.require(len(observed['links'])==2,'Incorrect exported link count');expected={q['follower']:q for q in links}
    for q in observed['links']:
        a=expected[q['follower']];w.require(q['leader']==a['leader'] and near(q['ratio'],ratio,1e-8) and q['leader_anchor']==q['follower_anchor']==0,'Exported absolute relationship differs')
    s.close_dialog(d,'Save reviewed tracks');path,after=s.save_scene('anchored',22,3);w.require(identities(parts)==identities(after),'Link compilation changed identities');j=next(p for p in joints(after) if not rotary(p))
    for p in joints(after):
        w.require(near(coord(p),0),'Track compilation moved geometry');w.require(len(keys(p))==len(keys(j)),'Follower key count differs')
        for a,b in zip(keys(p),keys(j)):w.require(near(a['time_seconds'],b['time_seconds']) and near(a['value'],b['value']*(ratio if rotary(p) else 1),1e-5),'Incorrect absolute track')
    s.reopen(path);_,loaded=s.save_scene('anchored_reopened',22,3);w.require(snapshot(after)==snapshot(loaded),'Absolute tracks lost on reopen')

def component_fixture(s):
    s.menu('Create','Box...');s.accept('Create Box',[5,5,5]);_,base=s.save_scene('single',1);s.select(base[0]);s.menu('Assembly','Make selected body a component...');s.accept('Make component',['S51Reusable']);_,source=s.save_scene('definition',1);s.select(source[0]);s.menu('Assembly','Insert component occurrence...')
    for v in (40,0,0):s.accept('Fixed component placement',[v])
    _,both=s.save_scene('occurrences',2);w.require(both[0]['component_definition_id']==both[1]['component_definition_id'] and both[0]['occurrence_id']!=both[1]['occurrence_id'],'Fixture component identities invalid');return both

def component_sync(s):
    both=component_fixture(s);s.select(both[0]);s.menu('Modify','Uniform scale (world origin)...');s.accept('Uniform scale about world origin',[2]);_,before=s.save_scene('edited',2);w.require(before[0]['geometry_token']!=both[0]['geometry_token'] and before[1]['geometry_token']==both[1]['geometry_token'],'Source edit fixture failed')
    s.select(before[0]);s.menu('Assembly','Review reusable component update...');d=s.dialog('Reviewed component update');s.report(d,'1 target occurrences');s.close_dialog(d,'No');_,cancel=s.save_scene('cancelled',2);w.require(snapshot(before)==snapshot(cancel),'Cancel changed component geometry')
    s.select(before[0]);s.menu('Assembly','Review reusable component update...');d=s.dialog('Reviewed component update');s.report(d,'1 target occurrences');s.close_dialog(d,'Yes');path,after=s.save_scene('updated',2);w.require(identities(before)==identities(after) and after[1]['geometry_token']!=before[1]['geometry_token'] and after[1]['placement_x']==40,'Synchronization did not preserve placement/identity and update target');s.menu('Edit','Undo');_,undo=s.save_scene('undo_sync',2);w.require(snapshot(undo)==snapshot(before),'Synchronization undo mismatch');s.menu('Edit','Redo');_,redo=s.save_scene('redo_sync',2);w.require(snapshot(redo)==snapshot(after),'Synchronization redo mismatch')
    s.menu('Create','Box...');s.accept('Create Box',[5,5,5]);_,ob=s.save_scene('obstacle_origin',3);s.select(ob[-1]);s.menu('Modify','Move (offset)...');s.accept('Translate (relative offset)',[43,0,0]);_,blocked=s.save_scene('obstacle',3);s.select(blocked[0]);s.menu('Assembly','Review reusable component update...');d=s.dialog('Reviewed component update');s.report(d,'Updated occurrences would interfere');s.close_dialog(d,'OK');_,unchanged=s.save_scene('rejected',3);w.require(snapshot(blocked)==snapshot(unchanged),'Rejected sync changed model');s.reopen(path);_,loaded=s.save_scene('sync_reopened',2);w.require(snapshot(after)==snapshot(loaded),'Synchronization persistence mismatch')

def workspace_filters(s):
    _,parts,_=conveyor(s)
    tab=s.control(s.main,'Industrial',types={'TabItem'});tab.click_input();w.wait_for(lambda:bool(tab.iface_selection_item.CurrentIsSelected),'Industrial ribbon selected',15)
    # The actual action labels are abbreviated in the ribbon, so confirm the
    # workspace selector value rather than guessing a click on a toolbar icon.
    picker=s.control(s.main,aid='WorkspaceSelector',types={'ComboBox'});w.wait_for(lambda:any(w.normalize(v)=='industrial' for v in values(picker)),'Industrial workspace selector',15)
    field=s.control(s.main,aid='ModelBrowserFilter',types={'Edit'});summary=s.control(s.main,aid='BrowserMatchSummary',types={'Text'})
    queries=[('joint:revolute',2),('joint:prismatic',1),('has:tracks',3),('assembly:__nonexistent_s51__',0),('',22)]
    for query,n in queries:
        s.set_value(field,query);w.wait_for(lambda:any(f'Showing {n} of 22 bodies' in x for x in values(summary)),'browser result '+query,15);s.capture('filter_'+str(n)+'_'+str(len(s.evidence)))
    _,after=s.save_scene('after_filters',22,3);w.require(snapshot(parts)==snapshot(after) and [p.get('visible') for p in parts]==[p.get('visible') for p in after],'Browser filter modified scene')

def drawing_batch(s):
    both=component_fixture(s);s.select(both[1]);s.menu('File','Export orthographic drawing SVG...')
    for title in ('Drawing projection','Drawing sheet','Drawing auxiliary view','General drawing notes','Drawing title block'):s.accept(title)
    svg=s.folder/'initial.svg';s.file_dialog('Export orthographic drawing SVG',svg,'Save');w.wait_for(lambda:svg.is_file() and svg.stat().st_size>0,'initial drawing exported',60)
    _,drawn=s.save_scene('drawing_source',2);w.require(drawn[1].get('drawing_settings'),'Drawing fixture not saved');s.select(drawn[0]);s.menu('Modify','Uniform scale (world origin)...');s.accept('Uniform scale about world origin',[2]);s.select(drawn[0]);s.menu('Assembly','Review reusable component update...');d=s.dialog('Reviewed component update');s.report(d,'1 target occurrences');s.close_dialog(d,'Yes');_,stale=s.save_scene('stale_sheet',2)
    s.menu('File','Review drawing source batch...');d=s.dialog('Review drawing source batch');s.button(d,'Inspect each selected sheet');s.report(d,'Select 1-12 saved sheets');w.require(not s.button_obj(d,'Refresh reviewed links').is_enabled(),'Empty selection enabled refresh')
    owners=s.control(d,'Saved drawing owners',types={'List','ListView','DataGrid'});item=s.control(owners,stale[1]['name'],types={'ListItem','DataItem','TreeItem'});item.set_focus()
    try:item.iface_toggle.Toggle()
    except Exception:item.click_input();s.keyboard.send_keys('{SPACE}')
    s.button(d,'Inspect each selected sheet');s.report(d,'REVIEWABLE');w.require(not s.button_obj(d,'Refresh reviewed links').is_enabled(),'Diagnostics bypassed batch review');s.button(d,'Review selected sheets');s.report(d,'1 changed of 1 selected');s.close_dialog(d,'Refresh reviewed links');path,after=s.save_scene('refreshed',2)
    old=stale[1]['drawing_settings'];new=after[1]['drawing_settings'];w.require(old['sheet_id']==new['sheet_id'] and old['source_geometry_token']!=new['source_geometry_token'] and snapshot(stale)==snapshot(after),'Drawing refresh changed solids or failed to update source');s.menu('Edit','Undo');_,undo=s.save_scene('undo_drawing',2);w.require(undo[1]['drawing_settings']==old,'Drawing undo mismatch');s.menu('Edit','Redo');_,redo=s.save_scene('redo_drawing',2);w.require(redo[1]['drawing_settings']==new,'Drawing redo mismatch');s.reopen(path);_,loaded=s.save_scene('drawing_reopened',2);w.require(loaded[1]['drawing_settings']==new,'Drawing refresh not persistent')

CASES={'D45_frame':frame,'D46_conveyor':conveyor_reopen,'D47_composition':compose,'D47_whole_pose':whole_pose,'D48_drilling':lambda s:machining(s,'drill'),'D49_facing':lambda s:machining(s,'face'),'D50_pocket':lambda s:machining(s,'pocket'),'D50_configuration':config,'D50_linked_pose':linked_pose,'D45_48_workspace_filters':workspace_filters,'D47_48_schedule_recipe':schedule_recipe,'D48_component_sync':component_sync,'D48_50_drawing_batch':drawing_batch,'D49_absolute_tracks':absolute_tracks}
SMOKE=('D48_drilling','D46_conveyor','D50_linked_pose','D50_configuration')

def gate(path,source):
    data=json.loads(path.read_text(encoding='utf-8-sig'))
    if data.get('schema')!='cadworkbench-github-native-build-v1' or data.get('ctestCount')!=130 or any(data.get(k)!='PASS' for k in ('nativeConfigure','nativeBuild','nativeCTest')):raise w.Blocked('Fresh native 130-test gate required')
    exe=Path(data['executable']).resolve();manifest=source/'SHA256SUMS.txt';w.require(w.sha(manifest)==data['sourceManifestSha256'],'Source manifest differs from build gate');w.require(w.sha(exe)==data['executableSha256'],'Executable changed after gate')
    w.require(data['executableSha256']!='4dfb052aae84acee7f8ef339705bf76738e3e0519cbc1e86cedda48ee04a1794','Protected HF1 executable is not a delta build')
    for k in ('runtimeBin','qtPluginPath'):w.require(Path(data[k]).is_dir(),'Missing runtime '+k)
    w.require((Path(data['qtPluginPath'])/'platforms/qwindows.dll').is_file(),'Missing qwindows platform plugin')
    w.require(exe==path.resolve().parents[1]/'Release/CADWorkbench.exe','Gate executable outside its own build tree')
    return data,exe

def main():
    ap=argparse.ArgumentParser();ap.add_argument('--plan-only',action='store_true');group=ap.add_mutually_exclusive_group();group.add_argument('--smoke',action='store_true');group.add_argument('--remaining',action='store_true');group.add_argument('--only',nargs='+',choices=CASES);ap.add_argument('--source',type=Path,default=ROOT);ap.add_argument('--gate',type=Path);ap.add_argument('--output',type=Path);ap.add_argument('--allow-active-desktop',action='store_true');a=ap.parse_args();selected=a.only or list(SMOKE if a.smoke else (k for k in CASES if k not in SMOKE) if a.remaining else CASES);w.require(len(selected)==len(set(selected)),'Duplicate case ID')
    if a.plan_only:print(json.dumps({'delta_only':True,'selected':selected,'native_ui_run':False},indent=2));return 0
    if os.name!='nt' or not a.allow_active_desktop or not a.gate or not a.output:ap.error('Windows active desktop, fresh --gate and fresh --output required')
    subprocess.run([sys.executable,'-B',str(a.source/'VERIFY_SOURCE.py')],check=True);data,exe=gate(a.gate,a.source)
    # Do not interfere with an existing user CAD session.
    check=subprocess.run(['powershell.exe','-NoProfile','-Command',"if (Get-Process CADWorkbench -ErrorAction SilentlyContinue) { exit 3 }"],capture_output=True)
    w.require(check.returncode==0,'Close existing CADWorkbench processes before delta QA')
    out=a.output.resolve();w.require(not out.is_relative_to(a.source.resolve()),'Keep evidence outside source');out.mkdir(parents=True,exist_ok=False);(out/'native_gate.json').write_text(json.dumps(data,indent=2),encoding='utf-8');results=[]
    for ident in selected:
        folder=out/ident;folder.mkdir();s=Delta(exe,data,folder);print('START',ident,flush=True);started=time.monotonic();status='BLOCKED';detail='Unknown'
        try:
            gate(a.gate,a.source);s.start();CASES[ident](s);s.capture('final');status='PASS';detail='Explicit delta assertions passed'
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
    gate(a.gate,a.source);report={'schema':'cad-delta51-candidate-v1','sourceManifestSha256':data['sourceManifestSha256'],'executableSha256':data['executableSha256'],'selected':selected,'results':results,'counts':dict(collections.Counter(r['status'] for r in results)),'formal_approval':False,'runnerSha256':w.sha(Path(__file__)),'coverage_complete':False};(out/'report.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
    with zipfile.ZipFile(str(out)+'.zip','x',compression=zipfile.ZIP_DEFLATED) as z:
        for p in out.rglob('*'):
            if p.is_file() and 'profile' not in p.relative_to(out).parts:z.write(p,p.relative_to(out.parent))
    print('Upload',str(out)+'.zip');return 0 if all(r['status']=='PASS' for r in results) else 3
if __name__=='__main__':raise SystemExit(main())
