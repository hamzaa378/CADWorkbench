"""Source contracts complement portable recipes and pending native tests."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
CORE=(ROOT/'src/core/IndustrialShaft35.cpp').read_text(encoding='utf-8')
UI=(ROOT/'src/ui/MainWindow.cpp').read_text(encoding='utf-8')
class ShaftIntegrationTests(unittest.TestCase):
    def test_single_atomic_merge(self):
        self.assertEqual(CORE.count('checkpoint();'),1)
        self.assertLess(CORE.index('BRepAlgoAPI_Common common'),CORE.index('checkpoint();'))
        self.assertIn('QVector<Part> merged=parts_',CORE)
        self.assertIn('parts_=std::move(merged)',CORE)
    def test_real_geometry_validated(self):
        for text in ('BRepAlgoAPI_Cut cut','BRepAlgoAPI_Fuse fuse','validShape(s','solids!=1','Analytical volume mismatch','after>=before','std::abs(overlap)>1e-4'):
            self.assertIn(text,CORE)
    def test_reusable_definitions_and_joints(self):
        for text in ('staged.insertComponentOccurrence','staged.makeComponent','staged.setFreeOccurrenceOrientation','staged.setPartMetadata','staged.addRevoluteJoint','staged.addRigidJoint','staged.setJointMotionKeyframesBatch'):
            self.assertIn(text,CORE)
    def test_nonempty_guard(self):
        for text in ('hasLiveRigidMateNetwork()','hasLiveArticulatedNetwork()','parts_.size()+','That module group already exists','A proposed occurrence name already exists'):
            self.assertIn(text,CORE)
    def test_ui_preview_and_commit(self):
        for text in ('S35IndustrialShaftAction','S35IndustrialShaftDialog','S35InterfaceInventory','S35RunningClearance','S35SeatClearance','S35MountingBoltCount','document_.createIndustrialShaft35'):
            self.assertIn(text,UI)
        self.assertIn('Nominal interface review',UI)
    def test_registered_native_and_portable(self):
        self.assertIn('src/core/IndustrialShaft35.cpp',(ROOT/'CMakeLists.txt').read_text())
        self.assertIn('industrialShaft35();',(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text())
        self.assertIn('industrial_shaft_35_portable_tests.cpp',(ROOT/'tools/run_portable_regressions.py').read_text())
if __name__=='__main__':unittest.main()
