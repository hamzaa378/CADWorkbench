"""Compile D90 rectangular planner, independently replay its actual path in OCP."""
import hashlib,json,math,shutil,subprocess,tempfile
from pathlib import Path
from manufacturing_job84 import replay

def run():
    root=Path(__file__).resolve().parents[1]; compiler=shutil.which('g++') or shutil.which('clang++')
    if not compiler:raise RuntimeError('C++ compiler required')
    with tempfile.TemporaryDirectory() as t:
        p=Path(t);src=p/'probe.cpp';exe=p/'planner'
        src.write_text('''#include "core/PocketProfiles90.h"
#include <iostream>
#include <iomanip>
int main(){cad::pocket90::Input in;in.rectangular=true;cad::pocket90::Result result;std::string why;if(!cad::pocket90::build(in,{},&result,&why)){std::cerr<<why;return 1;}std::cout<<"move,x_mm,y_mm,z_mm,rate_mm_min,status\\n"<<std::setprecision(17);for(auto& m:result.stages[0].travel.moves)std::cout<<m.kind<<','<<m.x<<','<<m.y<<','<<m.z<<','<<m.rate<<",UNISSUED_NOMINAL\\n";}
''')
        subprocess.run([compiler,'-std=c++20','-O1','-I',str(root/'src'),str(src),'-o',str(exe)],check=True)
        data=subprocess.check_output([str(exe)]);(p/'rectangle.csv').write_bytes(data)
        spec={'schema':'cadworkbench.manufacturing-job.v1','units':'mm','stock':{'width':50,'length':40,'thickness':10},'fixtures':[],'operations':[{'id':'rectangular_pocket','csv':'rectangle.csv','sha256':hashlib.sha256(data).hexdigest(),'safe_z':5,'max_depth':2,'radius':3,'flute_length':5,'envelope_height':10,'margin':1}]}
        (p/'input.json').write_text(json.dumps(spec));receipt=replay(p/'input.json',p/'result');expected=2*(240-(4-math.pi)*9)
        if not math.isclose(receipt['total_removed_mm3'],expected,abs_tol=1e-4):raise RuntimeError('Incorrect rounded pocket volume')
        return {'status':'PASS','scope':'Compiled planner independently replayed in OCP; not native application acceptance','removed_mm3':receipt['total_removed_mm3'],'remaining_mm3':receipt['remaining_mm3'],'expected_removed_mm3':expected,'sweeps':receipt['operations'][0]['sweeps']}
if __name__=='__main__':print(json.dumps(run(),indent=2))
