import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class MegaC81(unittest.TestCase):
    def test_persistent_variable_fillet(self):
        core=(ROOT/'src/core/ShapeFeatureTree.cpp').read_text();ui=(ROOT/'src/ui/MainWindow.cpp').read_text()
        for token in ('Variable-radius edge fillet','fillet->SetRadius(r1,r2,contour,1)','fillet->NbEdges(contour)!=1','manufacture81::radii','Variable fillet spine changed length or direction'):
            self.assertIn(token,core)
        self.assertIn('Variable-radius edge fillet',ui)
        self.assertIn('C81 reopen persistent radii',(ROOT/'tests/selected_edge_v160_tests.cpp').read_text())
    def test_geometry_derived_manufacturing(self):
        holes=(ROOT/'src/core/HoleTable.cpp').read_text();stock=(ROOT/'src/core/ManufacturingComparison81.cpp').read_text()
        for token in ('inspectAxialHolesImpl(local,&audit,error,true)','BRepAlgoAPI_Common obstruction','manufacture81::borePath','Stock X:'):
            self.assertIn(token,holes)
        for token in ('BRepAlgoAPI_Common overlap','BRepAlgoAPI_Cut missing','BRepAlgoAPI_Cut excess','manufacture81::balance','destination->parts_=std::move(parts)'):
            self.assertIn(token,stock)
        self.assertIn('ManufacturingComparison81.cpp',(ROOT/'CMakeLists.txt').read_text())
    def test_connected_trim_and_ui(self):
        surface=(ROOT/'src/core/SurfaceModeling.cpp').read_text();ui=(ROOT/'src/ui/EngineeringFoundations49.cpp').read_text()
        for token in ('splitSurfaceRegions81','side[edge[0]]==side[edge[1]]','builder.MakeShell(shell)','Connected trim area or partition audit failed'):
            self.assertIn(token,surface)
        for token in ('C81BorePathDialog','C81StockComparisonDialog','C81TrimRegionsDialog','document_.documentRevisionSerial()'):
            self.assertIn(token,ui)
    def test_remaining_assembly_guard(self):
        self.assertIn('reverseDistance-nominal',(ROOT/'src/core/CylinderJointAnchor71.h').read_text())
        self.assertIn('C81 rotated CAD bore path',(ROOT/'tests/cadcore_tests.cpp').read_text())
if __name__=='__main__':unittest.main()
