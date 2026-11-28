import csv
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Sprint62(unittest.TestCase):
    def test_persistence(self):
        source=(ROOT/'src/core/SceneDocument.cpp').read_text()
        for token in ('external62::validate(parts_,error)','external62::validate(candidate,error)','item.insert("external_component_62",part.externalComponent62)','item.contains("external_component_62")'):
            self.assertIn(token,source)
        self.assertIn('QJsonObject externalComponent62;', (ROOT/'src/core/SceneDocument.h').read_text())
    def test_atomic_update(self):
        source=(ROOT/'src/core/IndustrialLinearStage36.cpp').read_text()
        update=source[source.index('bool SceneDocument::reviewExternalComponentUpdate62'):source.index('bool SceneDocument::detachExternalComponentFamily62')]
        for token in ('revision62::adoption','externalScope62(*this,p,error)','equalSolid62(p.shape,expected)','audit36(staged.parts_,scope','if(audit.overlaps)','if(commit){checkpoint();parts_=std::move(staged.parts_);}'):
            self.assertIn(token,update)
        self.assertLess(update.index('equalSolid62'),update.index('checkpoint()'))
        self.assertLess(update.index('if(audit.overlaps)'),update.index('checkpoint()'))
    def test_guarded_legacy_commands(self):
        source=(ROOT/'src/core/SceneDocument.cpp').read_text()
        for method in ('duplicate','insertComponentOccurrence','linearPatternComponentOccurrences','circularPatternComponentOccurrences','synchronizeComponentOccurrences'):
            section=source.split('bool SceneDocument::'+method+'(',1)[1].split('bool SceneDocument::',1)[0]
            self.assertIn('externalComponent62.isEmpty()',section)
    def test_native_and_ui_contract(self):
        native=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('externalRevision62();','S62 insertion overlap and wrong revision rejected','S62 family conflict and overlap rollback','S62 stale approval rejected','S62 persisted binding reopen','S62 mixed binding rejected transactionally','S62 local divergence rejected','S62 detach whole family'):
            self.assertIn(token,native)
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text()
        for token in ('S62ExternalInsertAction','S62ExternalUpdateAction','S62ExternalDetachAction','Choose exact ORIGINAL package','Choose PROPOSED package revision','reviewExternalComponentUpdate62(id,oldBytes,newBytes,revision,false','reviewExternalComponentUpdate62(id,oldBytes,newBytes,revision,true'):
            self.assertIn(token,ui)
    def test_register(self):
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as f: rows=list(csv.DictReader(f))
        self.assertEqual(len(rows),14)
        self.assertTrue(all(r['legacy_policy']=='KEEP' and r['s62_remaining_gate'] for r in rows))
        self.assertIn('single-solid',next(r['s62_remaining_gate'] for r in rows if r['id']=='U10'))
if __name__=='__main__':unittest.main()
