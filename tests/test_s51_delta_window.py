import sys, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'tools/s51_delta_ui'))
from owner_window import owned_match
from windows_base import Blocked
class WindowPolicy(unittest.TestCase):
    def setUp(self):
        self.rows=[{'handle':1,'owner':0,'title':'CADWorkbench v1.70','class':'Qt'}, {'handle':2,'owner':1,'title':'Engineering worksheet','class':'Qt'}, {'handle':3,'owner':2,'title':'Input','class':'Qt'}, {'handle':4,'owner':3,'title':'Save project','class':'#32770'}, {'handle':5,'owner':1,'title':'Input','class':'Qt'}]
    def test_nested_and_sibling(self):
        self.assertEqual(owned_match(self.rows,'Input',2)['handle'],3)
        self.assertEqual(owned_match(self.rows,'Save project',2,native_file=True)['handle'],4)
        with self.assertRaises(Blocked):owned_match(self.rows,'Input',1)
    def test_same_title_successor(self):
        rows=self.rows+[{'handle':6,'owner':2,'title':'Input','class':'Qt'}]
        self.assertEqual(owned_match(rows,'Input',2,exclude={3})['handle'],6)
        with self.assertRaises(Blocked):owned_match(rows,'Input',2)
    def test_no_wrong_owner_or_file_class(self):
        self.assertIsNone(owned_match(self.rows,'Input',4))
        self.assertIsNone(owned_match(self.rows,'Input',2,native_file=True))
        self.assertIsNone(owned_match(self.rows,'Inp',2))
        with self.assertRaises(Blocked):owned_match(self.rows,'Input',99)
    def test_foreign_or_cycle(self):
        rows=self.rows+[{'handle':7,'owner':99,'title':'Input','class':'Qt'}]
        self.assertEqual(owned_match(rows,'Input',2)['handle'],3)
        rows=self.rows+[{'handle':7,'owner':7,'title':'Input','class':'Qt'}]
        with self.assertRaises(Blocked):owned_match(rows,'Input',2)
if __name__=='__main__':unittest.main()
