import csv
import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Sprint61(unittest.TestCase):
    def test_persistence_and_transaction(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();header=(ROOT/'src/core/SceneDocument.h').read_text()
        self.assertIn('QJsonObject profileFeature61;',header)
        for token in ('item.insert("profile_feature_61",part.profileFeature61)','item.contains("profile_feature_61")','trackedProfileGeometry61(review,p,error)','profiledeps61::node','planLinkedBodyOrder(candidate,nullptr,error)','rebindProfileInputs61(parts_,*staged','if(!propagateLinkedBodies(&candidate,error))return false;'):
            self.assertIn(token,core)
        edit=core[core.index('bool SceneDocument::reviewTrackedProfile61'):core.index('bool SceneDocument::detachTrackedProfile61')]
        self.assertLess(edit.index('planLinkedBodyOrder'),edit.index('buildProfileSolid54'))
        self.assertLess(edit.index('propagateLinkedBodies'),edit.index('checkpoint()'))
        self.assertIn('if(commit){checkpoint();parts_=std::move(candidate);}',edit)
    def test_bounded_reference_recovery(self):
        core=(ROOT/'src/core/SceneDocument.cpp').read_text();recovery=core[core.index('bool recoverUnchangedFace61'):core.index('bool linkedBooleanResult')]
        for token in ('number>256','candidate.Orientation()!=previous.Orientation()','BRepAlgoAPI_Common common(previous,candidate)','Multiple equivalent face candidates','Selected planar face changed','Sweep path changed','Explicit loft bore correspondence','prior->geometryToken!=ref.geometryToken'):
            self.assertIn(token,recovery)
    def test_ui_and_native_coverage(self):
        ui=(ROOT/'src/ui/MainWindow.cpp').read_text();native=(ROOT/'tests/articulated_assembly_scene_v170_tests.cpp').read_text()
        for token in ('S61TrackProfile','S61EditProfileAction','S61DetachProfileAction','reviewTrackedProfile61(id,request,revision,false','reviewTrackedProfile61(id,request,revision,true','trackedProfileCurrent61(part.id)'):
            self.assertIn(token,ui)
        for token in ('profileHistory61();','S61 unchanged face recovered','S61 changed face rolls back','S61 corrupted owner rejected','S61 protected source deletion','S61 detach releases source constraint'):
            self.assertIn(token,native)
    def test_legacy_keep_and_checkpoint(self):
        with (ROOT/'docs/UNIVERSAL_FEATURE_MIGRATION.csv').open() as file:rows=list(csv.DictReader(file))
        self.assertEqual(len(rows),14);self.assertTrue(all(r['legacy_policy']=='KEEP' for r in rows));self.assertTrue(all(r['s61_remaining_gate'] for r in rows))
        self.assertIn('Sprint 65',(ROOT/'docs/SPRINT61_PROFILE_HISTORY.md').read_text())
if __name__=='__main__':unittest.main()
