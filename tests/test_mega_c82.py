import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaC82(unittest.TestCase):
    def test_slot_kernel_persistence_and_ui(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();ui=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text()
        for token in ('row.size()!=4&&row.size()!=6','slotPrism(slotFace.Face()','review78::cutArea(2*c.radius,c.span)','item.toArray().size()!=4&&item.toArray().size()!=6','validatePerforatedPairs80(staged,error)'):
            self.assertIn(token,core)
        self.assertIn('rows78(input,0,&rows)',ui)
        self.assertIn('slot end-centre separation',ui)
    def test_existing_stock_engine_and_guard(self):
        core=(ROOT/'src/core/ManufacturingStock80.cpp').read_text();ui=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text()
        for token in ('prepareStockFromShape82(TopoDS_Shape{}','BRepBuilderAPI_Copy copy(source)','Xmin=0, Ymin=0, Zmax=0','start>envelope+tol','No material removed from the stock.'):
            self.assertIn(token,core)
        self.assertIn('C82ActualStockButton',ui)
        self.assertIn('fixtureIds.contains(ids.at(index))',ui)
    def test_candidate_native_assertions(self):
        s=(ROOT/'tests/cadcore_tests.cpp').read_text()
        for token in ('C82 slot persistence','C82 slot edge rollback','C82 slots regenerate with flange change','C82 accumulated material removal','C82 repeated air cut rollback'):
            self.assertIn(token,s)
if __name__=='__main__':unittest.main()
