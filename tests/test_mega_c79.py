import base64
import hashlib
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('cadscene_inspect', ROOT/'tools/cadscene_inspect.py')
mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
class SceneInspect(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.root=Path(self.tmp.name);self.src=self.root/'input.cadscene'
        self.payload=b'DBRep_DrawableShape\nmock payload'
        self.data={'schema':'cadworkbench.scene.v24','units':'mm','parts':[{'id':'one','name':'../../unsafe','brep':base64.b64encode(self.payload).decode()}]}
    def read(self):
        self.src.write_text(json.dumps(self.data));return mod.read_scene(self.src)
    def test_extract(self):
        report,bodies=self.read();original=self.src.read_bytes();out=self.root/'result'
        mod.extract(report,bodies,out)
        self.assertEqual((out/'body_0001.brep').read_bytes(),self.payload)
        self.assertEqual(report['source_sha256'],hashlib.sha256(original).hexdigest())
        self.assertEqual(self.src.read_bytes(),original)
        with self.assertRaises(ValueError):mod.extract(report,bodies,out)
    def test_invalid_schema(self):
        self.data['schema']='cadworkbench.scene.v25'
        with self.assertRaises(ValueError):self.read()
    def test_duplicate(self):
        self.data['parts']*=2
        with self.assertRaises(ValueError):self.read()
    def test_bad_brep(self):
        self.data['parts'][0]['brep']='***'
        with self.assertRaises(ValueError):self.read()
    def test_duplicate_json_key(self):
        self.src.write_text('{"schema":"cadworkbench.scene.v24","schema":"cadworkbench.scene.v24"}')
        with self.assertRaises(ValueError):mod.read_scene(self.src)
if __name__=='__main__':unittest.main()
