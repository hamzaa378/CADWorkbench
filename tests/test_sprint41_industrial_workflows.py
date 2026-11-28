"""Static source contracts, not native execution or UI acceptance."""
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8')
class Industrial41(unittest.TestCase):
    def test_registration(self):
        self.assertIn('src/core/IndustrialDesign41.h',read('CMakeLists.txt'))
        self.assertIn('industrial_design_41_portable_tests.cpp',read('tools/run_portable_regressions.py'))
    def test_creation_transaction(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::createFrameMembers41(',1)[1].split('bool SceneDocument::frameStockDemand41(',1)[0]
        for token in ('SceneDocument staged','frameLocal41','BRepBuilderAPI_Transform','validShape','solids!=1','volume36','audit36','if(commit){checkpoint();parts_=std::move(staged.parts_);}','frameMemberRecipe41'):self.assertIn(token,f)
    def test_measured_stock(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::frameStockDemand41(',1)[1].split('\n}\n',1)[0]
        for token in ('receiptDigest36','signature36','materialDensityKgPerM3','frameTransform41','Inverted()','BRepBndLib::AddOptimal','z1-z0','volume36'):self.assertIn(token,f)
        self.assertNotIn('checkpoint()',f)
    def test_persistence(self):
        f=read('src/core/SceneDocument.cpp');self.assertIn('item.insert("frame_member_recipe_41",part.frameMemberRecipe41)',f);self.assertIn('loaded.frameMemberRecipe41=raw.toObject()',f)
    def test_ui_contract(self):
        f=read('src/ui/MainWindow.cpp');
        for token in ('S41FrameAction','S41TransmissionAction','S41FrameRows','S41FramePreview','document_.createFrameMembers41(rows,false','document_.createFrameMembers41(reviewed,true','revision!=document_.documentRevisionSerial()','document_.frameStockDemand41','cad::industrial41::gear','cad::industrial41::screw'):self.assertIn(token,f)
    def test_qa_isolation(self):
        main=read('src/main.cpp');ui=read('src/ui/MainWindow.cpp');runner=read('RUN_S41_WINDOWS_NATIVE_GATE.ps1')
        for token in ('CADWORKBENCH_QA_PROFILE','.cadworkbench-qa-profile','QSettings::IniFormat','QSettings::UserScope','QSettings::SystemScope'):self.assertIn(token,main)
        self.assertIn('QDir(qa).absoluteFilePath("cad-workbench-recovery-v1")',ui)
        self.assertNotIn('QSettings("CADWorkbench","CADWorkbench")',ui)
        self.assertNotIn('QSettings settings("CADWorkbench","CADWorkbench")',ui)
        for token in ('-DVCPKG_MANIFEST_MODE=OFF','verify_s41_source_only.py','--no-tests=error','executableSha256','nativeCTest=\'NOT_RUN\''):self.assertIn(token,runner)
    def test_bom_receipt_normalization_hf1(self):
        f=read('src/core/IndustrialLinearStage36.cpp').split('bool SceneDocument::createFrameMembers41(',1)[1].split('bool SceneDocument::frameStockDemand41(',1)[0]
        self.assertLess(f.index('p.name.toUpper()'),f.index('signature36(p)'))
        self.assertLess(f.index('p.partNumber.size()>32'),f.index('signature36(p)'))
        self.assertIn('bomName.left(14)',f)
        self.assertIn('toHex().left(12)',f)
        self.assertIn('long member round trip',read('tests/articulated_assembly_scene_v170_tests.cpp'))
    def test_native_acceptance(self):self.assertIn('structuralMembers41();',read('tests/articulated_assembly_scene_v170_tests.cpp'))
if __name__=='__main__':unittest.main()
