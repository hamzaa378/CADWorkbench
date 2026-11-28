"""Sprint32 native-source contracts. Do NOT claim these compile Qt/OpenCascade."""
from pathlib import Path
import hashlib
import unittest
ROOT=Path(__file__).resolve().parents[1]

class Recovery32Contracts(unittest.TestCase):
    def source(self,name):return (ROOT/name).read_text(encoding='utf8')
    def test_native_apis_registered(self):
        cmake=self.source('CMakeLists.txt')
        for name in ('RecoveryCatalog32.h','SceneRecoveryBrowser32.h','SceneRecoveryBrowser32.cpp'):
            self.assertIn('src/core/'+name,cmake)
        self.assertIn('recovery_catalog_32_portable_tests.cpp',self.source('tools/run_portable_regressions.py'))
    def test_restoration_enforces_isolation(self):
        code=self.source('src/core/SceneRecoveryBrowser32.cpp')
        for token in ('QCryptographicHash::Sha256','isSymLink()',
                      'sameDirectory(', 'verifiedSnapshot(',
                      'dest.exists()', 'QSaveFile target(restored)',
                      'setDirectWriteFallback(false)', 'target.cancelWriting()',
                      'target.commit()', 'readCatalog(journalPath',
                      'original_project_untouched'):
            with self.subTest(token=token):self.assertIn(token,code)
        self.assertNotIn('SceneDocument::saveAs(',code)
    def test_ui_opt_in_is_real_and_has_manual_review(self):
        ui=self.source('src/ui/MainWindow.cpp')
        for token in ('autosaveOptIn",false','SceneAutosaveTimer31',
                      'createDetachedSceneAutosave31(', 'inspectSceneRecovery32(',
                      'restoreSceneRecovery32(', 'QFileDialog::getExistingDirectory(',
                      'QMessageBox::question(', 'QDir().mkpath(',
                      'auto* table=new QTableWidget', 'QFileInfo(folder).isSymLink()'):
            with self.subTest(token=token):self.assertIn(token,ui)
    def test_protect_other_eleven_ui_files(self):
        import ast
        text=self.source('tools/verify_s24_source_only.py')
        tree=ast.parse(text)
        assignment=[x.value for x in tree.body if isinstance(x,ast.Assign) and
                    any(getattr(t,'id',None)=='UI_SHA256' for t in x.targets)]
        expected=ast.literal_eval(assignment[0])
        files=sorted((ROOT/'src/ui').iterdir())
        self.assertEqual({p.name for p in files},set(expected)|{"EngineeringFoundations49.cpp"})
        for file in files:
            if file.name in {'MainWindow.cpp','MainWindow.h','EngineeringFoundations49.cpp'}:continue
            with self.subTest(name=file.name):
                self.assertEqual(hashlib.sha256(file.read_bytes()).hexdigest(),expected[file.name])
    def test_cleanup_not_auto_executed(self):
        file=ROOT.parent.parent/'CLEAN_OLD_CADWORKBENCH_DOWNLOADS_S32_SAFE_20261122.ps1'
        if not file.exists():self.skipTest('External optional cleanup script not in checkout')
        data=file.read_text(encoding='utf-8')
        for token in ('[switch]$Apply','PLAN_SHA256:', 'ConfirmPhrase',
                      'Snapshot $original','Snapshot $copied','Get-FileHash',
                      "if (!$Apply)", 'Remove-Item -LiteralPath $record.Path'):
            self.assertIn(token,data)
