import hashlib, json, sys, tempfile, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
import model_package53 as p
class ModelReuse53(unittest.TestCase):
    def fixture(self, payload=b'{"parts":[]}', **kw):
        head=dict(schema=1,name="Bearing bracket",author="Test",version="1",license="Test terms",bytes=len(payload),sha256=hashlib.sha256(payload).hexdigest())
        head.update(kw)
        return p.MAGIC+json.dumps(head,ensure_ascii=False).encode()+b"\n"+payload
    def test_roundtrip(self):
        h,s=p.decode(self.fixture(name="工具"));self.assertEqual(h["name"],"工具");self.assertEqual(s,b'{"parts":[]}')
    def test_corruption(self):
        for data in [self.fixture()[:-1],self.fixture()+b"x",self.fixture(sha256="0"*64),self.fixture(bytes=0),self.fixture(schema=2),self.fixture(schema=True),self.fixture(name=""),self.fixture(name="bad\nname"),self.fixture(name="😀"*61),self.fixture(extra=1),b"invalid"]:
            with self.subTest(data=data[:60]),self.assertRaises(ValueError):p.decode(data)
    def test_extract_no_overwrite(self):
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/"copy.cadscene"
            p.extract(path,b"original")
            with self.assertRaises(FileExistsError):p.extract(path,b"replacement")
            self.assertEqual(path.read_bytes(),b"original")
    def test_ui_wiring(self):
        ui=(ROOT/"src/ui/MainWindow.cpp").read_text()
        for token in ("S53ModelLibraryAction","S53PublishModelAction","S53ExtractModelAction","S53InsertModelAction","S53FaceExtrudeAction","S53SolidLoftAction","insertAssemblySnapshotPath53(chosen)","extractModelPackagePath53(chosen)","document_.insertAssemblySnapshot47(source","document_.commitProfileSolid54"):
            self.assertIn(token,ui)
        self.assertIn("Qt::PlainText",ui)
    def test_kernel_guard_wiring(self):
        src=(ROOT/"src/core/SceneDocument.cpp").read_text().split("bool SceneDocument::buildFaceSolid53",1)[1].split("bool SceneDocument::thickenSurfaceBody",1)[0]
        for token in ("body->geometryToken!=ref.geometryToken","BRepPrimAPI_MakePrism","BRepOffsetAPI_ThruSections","validShape(solid,error)","reviewedRevision!=documentRevisionSerial()","checkpoint();parts_.append"):
            self.assertIn(token,src)
    def test_old_commands_retained(self):
        ui=(ROOT/"src/ui/MainWindow.cpp").read_text()
        for token in ("Sweep circular profile...","Sweep rectangular profile...","Circular loft...","Rectangular to circular transition...","Lofted surface through rectangular sections..."):
            self.assertIn(token,ui)
