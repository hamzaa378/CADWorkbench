"""Guard boundaries that portable C++ cannot verify against native OCCT/Qt.
This is source-contract testing only, NOT a claim of successful MSVC compilation.
"""
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]


class Sprint29IntegrationContracts(unittest.TestCase):
    def text(self, path):
        return (ROOT / path).read_text(encoding="utf-8")

    def test_cmake_registers_native_adapters(self):
        cmake = self.text("CMakeLists.txt")
        for name in ("OcctMultiWitnessAdapter29.cpp",
                     "ArticulatedPoseSceneBridge29.cpp",
                     "EngineeringHistorySceneAdapter29.cpp"):
            with self.subTest(name=name):
                self.assertIn("src/core/" + name, cmake)

    def test_kernel_history_is_required(self):
        source = self.text("src/core/OcctMultiWitnessAdapter29.cpp")
        for requirement in ("Modified(source)", "Generated(source)",
                            "BRepCheck_Analyzer", "belongs(stage.after",
                            "outputWitnesses", "Independently transported topology witnesses"):
            with self.subTest(requirement=requirement):
                self.assertIn(requirement, source)

    def test_pose_bridge_revalidates_document_and_time(self):
        source = self.text("src/core/ArticulatedPoseSceneBridge29.cpp")
        for requirement in ("saved.documentRevisionSerial()", "saved.designGeometryFingerprint()",
                            "sourceFrameAlignmentIndependentlyVerified", "expectedGeometryTokens",
                            "time<startSeconds||time>endSeconds", "BRepCheck_Analyzer"):
            with self.subTest(requirement=requirement):
                self.assertIn(requirement, source)

    def test_review_stays_unissued(self):
        source = self.text("src/core/EngineeringHistorySceneAdapter29.cpp")
        self.assertIn('"manufacturing_approval_issued",false', source)
        self.assertIn('previewIntegratedEngineeringRevision(', source)
        self.assertNotIn("setShapeFeatureTreesBatch(", source)

    def test_three_portable_suites_registered(self):
        registry = self.text("tools/run_portable_regressions.py")
        for name in ("multi_witness_lineage_29_portable_tests.cpp",
                     "assembly_joint_pose_planner_29_portable_tests.cpp",
                     "engineering_revision_chain_29_portable_tests.cpp"):
            self.assertIn('"' + name + '"', registry)


if __name__ == "__main__":
    unittest.main()
