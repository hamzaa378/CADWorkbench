import base64, hashlib, json, sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools'))
from verify_native_job88 import audit

class BundleTest(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup);self.root=Path(self.tmp.name)
        self.job={'schema':'cadworkbench.native-manufacturing-job.v1','units':'mm','stock':{'width':50,'length':40,'thickness':10},'fixtures':[], 'operations':[{'id':'a','safe_z':5,'max_depth':2,'home_rate':1000,'moves':[['RAPID_XY',10,0,5,100],['FEED_Z',10,0,-2,50],['RETRACT_Z',10,0,5,100]]}]}
        self.scene={'schema':'cadworkbench.scene.v24','units':'mm','parts':[{'id':x,'name':x,'brep':base64.b64encode(b'SYNTHETIC_TEST_NOT_GEOMETRY').decode()} for x in ('a','b')]}
        self.receipt={'schema':'cadworkbench.native-job-receipt.v1','status':'UNISSUED','fixture_count':0,'source_body_id':'','source_geometry_token':'','initial_mm3':20000,'remaining_mm3':19900,'operations':[{'id':'a','input_body_id':'a','output_body_id':'b','input_mm3':20000,'remaining_mm3':19900,'removed_mm3':100,'moves_including_home':4,'distance_mm':34,'nominal_seconds':60*(10/100+7/50+7/100+10/1000)}]}
        self.write()
    def write(self):
        for name,obj in [('job.json',self.job),('stock_stages.cadscene',self.scene)]:
            b=json.dumps(obj).encode();(self.root/name).write_bytes(b);self.receipt[('job' if name=='job.json' else 'scene')+'_sha256']=hashlib.sha256(b).hexdigest()
        (self.root/'receipt.json').write_text(json.dumps(self.receipt))
    def reject(self):
        with self.assertRaises(ValueError):audit(self.root)
    def test_consistent(self):self.assertEqual(audit(self.root)['status'],'CONSISTENT_UNISSUED')
    def test_tampered_bytes(self):(self.root/'job.json').write_text('{}');self.reject()
    def test_chain(self):self.receipt['operations'][0]['output_body_id']='wrong';self.write();self.reject()
    def test_volume(self):self.receipt['operations'][0]['removed_mm3']=90;self.write();self.reject()
    def test_metrics(self):self.receipt['operations'][0]['distance_mm']=33;self.write();self.reject()
    def test_bad_rapid(self):self.job['operations'][0]['moves'][0][3]=0;self.write();self.reject()
    def test_extra_file(self):(self.root/'extra').touch();self.reject()
    def test_duplicate_id(self):self.scene['parts'][1]['id']='a';self.write();self.reject()
    def test_missing_home(self):self.receipt['operations'][0]['moves_including_home']=3;self.write();self.reject()
if __name__=='__main__':unittest.main()
