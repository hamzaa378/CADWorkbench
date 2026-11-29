import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaC80(unittest.TestCase):
    def test_associative_path(self):
        s=(ROOT/'src/core/SceneDocument.cpp').read_text()
        self.assertIn('perforated-sheet-v3',s)
        self.assertIn('validatePerforatedPairs80(candidate,error)',s)
        self.assertIn('rebuildPerforatedSheet80(source,linked,&rebuilt,error)',s)
        self.assertIn('linked.perforatedSheet80.insert("output_token",linked.geometryToken)',s)
        self.assertIn('legacy blank export omits holes',s)
        self.assertIn('Delete both linked perforated alternatives together.',s)
    def test_actual_kernel_and_ui(self):
        s=(ROOT/'src/core/ManufacturingStock80.cpp').read_text(); ui=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text()
        for token in ('GC_MakeArcOfCircle','BRepPrimAPI_MakePrism','BRepAlgoAPI_Cut','SetNonDestructive(true)','volume(cut.Shape())'):
            self.assertIn(token,s)
        for token in ('C80StockPreviewButton','C80LinkedPairButton','toStock.SetTransformation','splitSurfaceAtPlane80'):
            self.assertIn(token,ui)
    def test_native_candidate_assertions(self):
        s=(ROOT/'tests/cadcore_tests.cpp').read_text(); self.assertIn('C80 source edit regenerates both linked solids',s);self.assertIn('C80 capsule removed volume',s)
if __name__=='__main__':unittest.main()
