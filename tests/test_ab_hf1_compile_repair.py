import re, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class CompileRepair(unittest.TestCase):
    def test_target_bigobj(self):
        text=(ROOT/'CMakeLists.txt').read_text()
        for target in ('cadcore','CADWorkbench'):
            self.assertRegex(text,rf'target_compile_options\({target}\s+PRIVATE[^)]*/bigobj')
    def test_private_helper(self):
        code=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text()
        header=(ROOT/'src/core/SceneDocument.h').read_text()
        self.assertIn('static bool transformSubassemblyMember76(',header)
        self.assertIn('bool SceneDocument::transformSubassemblyMember76(',code)
        self.assertNotIn('bool transformSubassemblyMember76(',code)
        self.assertIn('if(!validShape(shape,error))return false;',code)
    def test_resume_guards(self):
        code=(ROOT/'BUILD_AB_FINAL_NATIVE.ps1').read_text()
        for term in ('ResumeFailedBuild','54418d71c7219b42dfa1439134e0552eb00670fd99bb1afaadf82880021e74ee','CMAKE_HOME_DIRECTORY:INTERNAL=','CMAKE_CACHEFILE_DIR:INTERNAL=','verification_before_HF1_','Unexpected existing application executable'):
            self.assertIn(term,code)
if __name__=='__main__':unittest.main()
