import importlib.util
import pathlib
import stat
import tempfile
import unittest
import zipfile

spec = importlib.util.spec_from_file_location(
    "bridge", pathlib.Path(__file__).resolve().parents[1] / "tools" / "vehicle_porter_bridge.py")
bridge = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bridge)


class ArchiveTests(unittest.TestCase):
    def test_valid(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            with zipfile.ZipFile(root / "in.zip", "w") as z:
                z.writestr("car/model.obj", "v 0 0 0")
            bridge.extract_zip(root / "in.zip", root / "out")
            self.assertEqual((root / "out/car/model.obj").read_text(), "v 0 0 0")

    def test_unsafe(self):
        for name in ("../escape", "/absolute", "C:/escape", "car\\..\\escape", ".. /escape", "CON.txt"):
            with self.subTest(name=name), tempfile.TemporaryDirectory() as tmp:
                root = pathlib.Path(tmp)
                with zipfile.ZipFile(root / "in.zip", "w") as z:
                    z.writestr(name, "bad")
                with self.assertRaises(ValueError):
                    bridge.extract_zip(root / "in.zip", root / "out")
                self.assertFalse((root / "out").exists())

    def test_symlink(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = pathlib.Path(tmp)
            info = zipfile.ZipInfo("link")
            info.create_system = 3
            info.external_attr = (stat.S_IFLNK | 0o777) << 16
            with zipfile.ZipFile(root / "in.zip", "w") as z:
                z.writestr(info, "../escape")
            with self.assertRaises(ValueError):
                bridge.extract_zip(root / "in.zip", root / "out")


if __name__ == "__main__":
    unittest.main()
