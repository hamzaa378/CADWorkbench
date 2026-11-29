#!/usr/bin/env python3
"""C83 consolidated real Windows UI candidate gate; plan-only never constitutes acceptance."""
from pathlib import Path
import csv, math, re, time
import run_ab_final77 as ab
import hf3_recovery83 as recovery
from fixtures_c83 import NAMES,validate
r=ab.r;w=r.w

def gate(path,source):
    data,exe=ab.gate(path,source)
    w.require(data.get('megaCIntegration')==83,'C83 native gate required')
    w.require(data['executableSha256']!='1e67340ba52bda834281f5ab62100b3efc46a9aafb0f6aaf55db6b9021535bf8','Protected A+B executable cannot establish Mega C acceptance')
    validate(path.parent/'c83_ui_fixtures',path.parent/'c83_fixture_index.json',data['c83FixtureIndexSha256'])
    return data,exe

def fixture(s,name):
    folder=s.exe.parent.parent/'verification'/'c83_ui_fixtures';p=folder/(name+'.cadscene')
    s.reopen(p);path,parts=s.save_scene('fixture_copy',NAMES[name]);r.unchanged(r.read(p)['parts'],parts);return path,parts

def multi(s,parts):
    # Exact body labels, explicit native key-down and guaranteed release.
    import ctypes
    from pywinauto import mouse
    s.body_mode();s.select(parts[0]);tree=s.control(s.main,'Design bodies tree',aid='S41ModelTree',types={'Tree','DataGrid','Table'})
    u=ctypes.windll.user32;vk=0x11
    for p in parts[1:]:
        row=s.control(tree,recovery.surface_label(p),types={'TreeItem','DataItem'},prefix=False);rect=row.rectangle()
        r.hf1.click_selected(rect,(rect.width()//2,rect.height()//2),True,lambda xy:mouse.click(button='left',coords=xy),lambda:bool(u.GetAsyncKeyState(vk)&0x8000),lambda down:u.keybd_event(vk,0,0 if down else 2,0),time.sleep)
    s.capture('exact_multi_selection')

def add_surface(s,before,name,path_label):
    path,after=s.save_scene(path_label,len(before)+1)
    new=[p for p in after if p['id'] not in {b['id'] for b in before}];w.require(len(new)==1 and new[0]['name']==name and new[0].get('body_type')=='surface','Expected new independent surface')
    r.unchanged(before,[p for p in after if p['id'] in {b['id'] for b in before}]);return path,after,new[0]

def sew(s,base,cancel=False):
    multi(s,base);s.menu('Create','Review sewn surface seams and create shell...')
    for value in (.01,.001,1,11):s.accept('Surface seam review',[value])
    d=s.dialog('Detached sewn shell review');report=s.report(d,'SAMPLED_TANGENT');w.require('Faces: 2; free edges: 6' in report and 'tangent-plane passes: 1' in report,'Sewing topology or sampled tangent mismatch')
    if cancel:s.close_dialog(d,'Cancel');return
    s.close_dialog(d,'Create reviewed shell...');s.accept('Create reviewed shell',['QA Sewn Shell']);return add_surface(s,base,'QA Sewn Shell','sewn')

def sewing(s):
    _,base=fixture(s,'seam_pair');sew(s,base,True);_,parts=s.save_scene('cancelled',2);r.unchanged(base,parts)
    path,after,_=sew(s,base);r.undo_reopen(s,base,after,path)

def split_face(s):
    _,base=fixture(s,'seam_pair');s.select(base[0]);s.menu('Create','Split surface face by arbitrary plane...');s.accept('Plane split',['4,0,0,1,0,0']);d=s.dialog('Reviewed plane split');t=s.report(d,'Detached plane split: original 50 mm², fragments 50 mm²');w.require('20 mm²' in t and '30 mm²' in t,'Wrong split area inventory');s.close_dialog(d,'Create selected fragment...');s.accept('Create reviewed fragment',['QA Face Trim']);p,a,_=add_surface(s,base,'QA Face Trim','trimmed_face');r.undo_reopen(s,base,a,p)

def trim_regions(s):
    _,base=fixture(s,'seam_pair');_,three,shell=sew(s,base);s.select(shell);s.menu('Create','Trim connected surface regions by plane...');s.accept('Connected trim plane',['4,0,0,1,0,0']);d=s.dialog('Connected surface trim review');t=s.report(d,'Connected trim groups');w.require('2 faces, 40 mm²' in t and '2 faces, 60 mm²' in t,'Wrong connected shell inventory');s.close_dialog(d,'Create selected region...');s.accept('Connected trimmed surface',['QA Trim Region']);p,a,_=add_surface(s,three,'QA Trim Region','trimmed_region');r.undo_reopen(s,three,a,p)

ROWS='1,16,12,4,8,30\n2,12,12,4'
def linked_receipts(parts,source):
    children=[p for p in parts if p.get('linked_folded_flat_blank',{}).get('type')=='perforated-sheet-v3'];w.require(len(children)==2,'Missing linked folded/flat pair')
    for p in children:
        link=p['linked_folded_flat_blank'];rec=link['recipe'];w.require(link['source_id']==source['id'] and link['source_token']==source['geometry_token'] and rec['output_token']==p['geometry_token'] and rec['rows']==[[1,16,12,4,8,30],[2,12,12,4]],'Invalid linked cut receipt')
    w.require({p['linked_folded_flat_blank']['recipe']['role'] for p in children}=={0,1},'Invalid paired role inventory');return children

def dxf_types(path):
    lines=path.read_text(encoding='utf-8-sig').splitlines();w.require(len(lines)%2==0,'Invalid DXF group pairs')
    return [v.strip() for k,v in zip(lines[::2],lines[1::2]) if k.strip()=='0']

def sheet_pair(s):
    _,base=fixture(s,'sheet_recipe');s.select(base[0]);s.menu('Inspect','Develop folded sheet with proposed holes...')
    for v in (.4,2,3,2):s.accept('Sheet layout',[v])
    s.multiline('Proposed holes',ROWS);d=s.dialog('Developed sheet review');t=s.report(d,'slot span 8');w.require('angle 30' in t,'Slot angle missing')
    out=s.export(d,'Export review DXF...','Export unissued sheet layout','mixed.dxf');types=dxf_types(out);w.require(types.count('ARC')==2 and types.count('CIRCLE')==1 and types.count('LINE')>=6,'DXF exact slot/hole entities missing')
    dh=s.hwnd(d);s.button(d,'Create/update linked pair in this project...');c=s.dialog('Linked sheet pair',parent=d);s.report(c,'two linked alternatives');s.close_dialog(c,'Yes');w.wait_for(lambda:not any(x['handle']==dh for x in w.native_windows(s.proc.pid)),'sheet review closed',60)
    path,parts=s.save_scene('linked_pair',3);src=next(p for p in parts if p['id']==base[0]['id']);children=linked_receipts(parts,src)
    def edit(text):
        s.select(src);s.menu('Edit','Edit folded sheet-metal body...');s.accept('Edit folded sheet-metal body',[text,'90,-90,90','2,2,2',25,1])
    edit('8,25,30,25');d=s.dialog('Folded-sheet edit preflight');s.capture('invalid_flange',d);s.close_dialog(d,'OK');_,rejected=s.save_scene('invalid_flange_unchanged',3);r.unchanged(parts,rejected);linked_receipts(rejected,next(p for p in rejected if p['id']==src['id']))
    edit('40,25,30,25');s.msg('Review folded-body change','proposed geometry passed','Yes');final,after=s.save_scene('regenerated',3);src2=next(p for p in after if p['id']==src['id']);derived=linked_receipts(after,src2)
    w.require({p['id'] for p in derived}=={p['id'] for p in children} and all(p['geometry_token']!=next(x['geometry_token'] for x in parts if x['id']==p['id']) for p in after),'Sheet edits did not regenerate all three solids');loaded=r.undo_reopen(s,parts,after,final);linked_receipts(loaded,next(p for p in loaded if p['id']==src['id']))

def variable_fillet(s):
    _,base=fixture(s,'variable_fillet');s.select(base[0]);s.menu('Edit','General feature tree for any body...');d=s.dialog('General feature tree — '+base[0]['name']);s.button(d,'Edit dimensions');c=s.dialog('Feature dimensions: Variable-radius edge fillet',parent=d)
    # Existing anchored feature: edge index is disabled; only radii are editable.
    fields=sorted(s.fields(c),key=lambda x:x.rectangle().top);w.require(len(fields)==2,'Expected two editable radius fields')
    for ctl,v in zip(fields,(.6,1.2)):s.set_value(ctl,v)
    s.close_dialog(c,'OK');s.button(d,'Validate staged geometry (dry run)');s.report(d,'Dry run passed: 1 features regenerated');s.close_dialog(d,'Save');path,after=s.save_scene('revised_fillet',1);p=after[0];node=p['shape_feature_tree']['nodes'][0];params=node['parameters'];w.require(p['id']==base[0]['id'] and p['geometry_token']!=base[0]['geometry_token'] and node['operation']=='Variable-radius edge fillet' and params['radius_start']==.6 and params['radius_end']==1.2 and 'edge_x' in params,'Persistent variable blend did not update');r.undo_reopen(s,base,after,path)

def bore_path(s):
    _,base=fixture(s,'rotated_bore');s.select(base[0]);s.menu('Inspect','Recognize CAD bores and plan nominal drilling...');s.accept('Drilling stock axes',['0,0,0,0,0,-1,1,0,0']);s.accept('Nominal drilling parameters',['6,5,100,1000,4']);d=s.dialog('CAD-derived nominal bore path');s.report(d,'Matched 1 bores');out=s.export(d,'Export unissued CSV...','Export nominal bore path','recognized.csv')
    with out.open(encoding='utf-8-sig',newline='') as f:rows=list(csv.DictReader(f))
    w.require(len(rows)==7 and all(x['status']=='UNISSUED_NOMINAL' and abs(float(x['x_mm'])-10)<1e-5 and abs(float(x['y_mm'])-12)<1e-5 for x in rows) and abs(min(float(x['z_mm']) for x in rows)+10)<1e-5,'Incorrect rotated bore path')
    w.require((Path(str(out)+'.setup.txt')).is_file(),'Missing setup receipt');s.close_dialog(d);_,after=s.save_scene('bore_unchanged',1);r.unchanged(base,after)

def cut_csv(s,name,y):
    p=s.folder/name;p.write_text('move,x_mm,y_mm,z_mm,rate_mm_min,status\n'+''.join(f'{kind},{x},{y},{z},{rate},UNISSUED_NOMINAL\n' for kind,x,z,rate in [('RAPID_XY',10,5,100),('FEED_Z',10,-2,50),('FEED_XY',30,-2,100),('RETRACT_Z',30,5,100)]),encoding='utf-8');return p

def review_path(s,path,cad=False,stock_selected=False):
    s.menu('Inspect','Review nominal toolpath against fixture envelopes...');s.file('Open nominal toolpath CSV',path)
    for v in (5,2,3,5,0):s.accept('Fixture review',[v])
    if cad:
        s.msg('CAD fixture envelopes','selected solid bodies','Yes');s.accept('Stock frame',['0,0,0,1,0,0,0,0,1'])
    else:
        if stock_selected:s.msg('CAD fixture envelopes','selected solid bodies','No')
        s.multiline('Fixture boxes','100,100,0,110,110,10')
    return s.dialog('Continuous nominal fixture envelope review')

def cad_fixture(s):
    _,base=fixture(s,'comparison');s.select(base[0]);d=review_path(s,cut_csv(s,'fixture_path.csv',10),True);t=s.report(d,'Fixture 1: QA Design Target');m=re.search(r'(\d+) conservative possible contact events',t);w.require(m and int(m[1])>0,'Expected continuous fixture envelope contact');s.close_dialog(d);_,after=s.save_scene('fixture_unchanged',2);r.unchanged(base,after)

def stock(s):
    # Start from an empty document (no CAD fixture selection).
    d=review_path(s,cut_csv(s,'first.csv',10));s.report(d,'0 conservative possible contact events');s.button(d,'Simulate ideal rectangular stock...');s.accept('Ideal stock preview',['50,40,10,3,5'],parent=d);q=s.dialog('Unissued stock preview',parent=d);s.report(q,'removed 296.548668 mm3');s.close_dialog(q,'Yes');first=s.folder/'first_stock.cadscene';s.file('Save ideal machined stock project',first,'Save',d);w.wait_for(first.is_file,'first stock output',90);s.report(d,'Saved:');s.close_dialog(d);one=w.scene(first,1)
    s.reopen(first);_,before=s.save_scene('first_copy',1);r.unchanged(one,before)
    # Reopening resets browser selection; explicitly clear body selection via viewport empty background if needed.
    # The fixture review uses a fresh document selection; a selected stock must not be a CAD fixture.
    s.select(before[0]);d=review_path(s,cut_csv(s,'second.csv',25),stock_selected=True);s.button(d,'Continue on actual CAD stock...');c=s.dialog('Actual stock preview',parent=d);s.close_dialog(c,'OK');s.accept('Actual stock cutter',['3,5'],parent=d);q=s.dialog('Unissued actual stock preview',parent=d);t=s.report(q,'remaining 19406.902664 mm3');w.require('removed 296.548668 mm3' in t,'Second cutting stage mismatch');s.close_dialog(q,'Yes');second=s.folder/'second_stock.cadscene';s.file('Save continued machined stock project',second,'Save',d);w.wait_for(second.is_file,'continued stock output',90);s.report(d,'Saved:');s.close_dialog(d);two=w.scene(second,1);w.require(two[0]['brep']!=one[0]['brep'],'Continued stock geometry did not change');_,unchanged=s.save_scene('source_unchanged',1);r.unchanged(before,unchanged);s.reopen(second);_,reopened=s.save_scene('second_reopened',1);r.unchanged(two,reopened)

def comparison(s):
    _,base=fixture(s,'comparison');multi(s,base);s.menu('Inspect','Compare machined stock to target solid...');s.accept('Stock comparison');d=s.dialog('Exact B-rep stock difference review');t=s.report(d,'Missing target material 100 mm3; excess stock 100 mm3');w.require('common 900 mm3' in t and 'Target QA Design Target' in t and 'Stock QA Machined Stock' in t,'Wrong role assignment or common volume');out=s.export(d,'Save independent difference project...','Save stock difference bodies','differences.cadscene');parts=w.scene(out,2);w.require({p['name'] for p in parts}=={'Missing target material 1','Excess stock material 1'},'Difference regions missing');s.close_dialog(d);_,after=s.save_scene('comparison_unchanged',2);r.unchanged(base,after);s.reopen(out);_,loaded=s.save_scene('differences_reopened',2);r.unchanged(parts,loaded)

NEW={'C83_sewing':sewing,'C83_plane_split':split_face,'C83_connected_trim':trim_regions,'C83_linked_slots':sheet_pair,'C83_variable_fillet_edit':variable_fillet,'C83_rotated_bore':bore_path,'C83_cad_fixture':cad_fixture,'C83_successive_stock':stock,'C83_stock_comparison':comparison}
CASES={**ab.BASE,**ab.INHERITED,**ab.NEW,**NEW}
SMOKE=tuple(dict.fromkeys((*r.SMOKE,'D64_boundary_patch',*ab.NEW,*NEW)))
if __name__=='__main__':
    r.CASES=dict(CASES);r.CASES['D64_boundary_patch']=recovery.install(r);r.SMOKE=SMOKE;r.gate=gate
    raise SystemExit(r.main(scope='C83 consolidated Mega A+B+C scoped live candidate acceptance; no industrial qualification',runner_path=Path(__file__)))
