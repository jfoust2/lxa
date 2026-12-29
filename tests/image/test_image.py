"""lxa-image: listing and extracting Amiga disk images (Phase 262).

LXA_IMAGE names the lxa-image executable (CTest sets it).
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mkimage  # noqa: E402

TOOL = os.environ.get("LXA_IMAGE", "lxa-image")


def run(*args):
    p = subprocess.run([TOOL] + [str(a) for a in args], capture_output=True)
    return p.returncode, p.stdout.decode("latin-1"), p.stderr.decode("latin-1")


def xattr(path, name):
    if not hasattr(os, "getxattr"):
        return None                     # Windows/macOS: not checked here
    try:
        return os.getxattr(path, name).decode()
    except OSError:
        return ""


class ImageTest(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(prefix="lxa-image-")

    def tearDown(self):
        shutil.rmtree(self.d, ignore_errors=True)

    def write(self, name, data):
        p = os.path.join(self.d, name)
        with open(p, "wb") as f:
            f.write(data)
        return p

    def check_extract(self, img, files, part=None):
        out = os.path.join(self.d, "out")
        args = ["extract", img] + (["-p", part] if part is not None else []) + [out]
        rc, so, se = run(*args)
        self.assertEqual(rc, 0, se)
        self.assertIn("soft link", se)          # reported, not extracted
        root = os.path.join(out, "TestDisk")
        for rel, data in files.items():
            with open(os.path.join(root, *rel.split("/")), "rb") as f:
                self.assertEqual(f.read(), data, rel)
        self.assertFalse(os.path.exists(os.path.join(root, "Soft")))
        if xattr(root, "user.amiga.protection") is not None:
            self.assertEqual(xattr(os.path.join(root, "C", "Tool"), "user.amiga.protection"), "00000044")
            self.assertEqual(xattr(os.path.join(root, "Readme"), "user.amiga.comment"), "the first file")
        # the date of the disk (local time), not the extraction time
        self.assertLess(os.path.getmtime(os.path.join(root, "Readme")), 700000000)
        return root

    def test_ofs_floppy(self):
        v, files = mkimage.sample(ffs=False)
        img = self.write("ofs.adf", v.build())
        rc, so, _ = run("info", img)
        self.assertEqual(rc, 0)
        self.assertIn("DOS\\0", so)
        self.assertIn("volume TestDisk", so)
        self.check_extract(img, files)

    def test_ffs_floppy(self):
        v, files = mkimage.sample(ffs=True)
        img = self.write("ffs.adf", v.build())
        self.check_extract(img, files)

    def test_list(self):
        v, files = mkimage.sample(ffs=True)
        img = self.write("ffs.adf", v.build())
        rc, so, _ = run("ls", img, "-R")
        self.assertEqual(rc, 0)
        self.assertIn("40000", so)                # C/Big
        self.assertIn("C/Tool", so)
        self.assertIn("Soft -> TestDisk:C/Tool", so)
        self.assertIn("-s--r-ed", so)           # C/Tool: s set, write forbidden
        rc, so, _ = run("ls", img, "c/tool")      # case-insensitive lookup
        self.assertEqual(rc, 0)
        self.assertIn("Tool", so)

    def test_rdb_hard_disk(self):
        v, files = mkimage.sample(ffs=True)
        img = self.write("hd.hdf", mkimage.rdb_image(v.build(), "DH1"))
        rc, so, _ = run("info", img)
        self.assertEqual(rc, 0)
        self.assertIn("DH1", so)
        self.assertIn("DOS\\1", so)
        self.check_extract(img, files, part=0)

    def test_extract_one_drawer(self):
        v, files = mkimage.sample(ffs=False)
        img = self.write("ofs.adf", v.build())
        out = os.path.join(self.d, "one")
        rc, _, se = run("extract", img, "C", out)
        self.assertEqual(rc, 0, se)
        with open(os.path.join(out, "C", "Big"), "rb") as f:
            self.assertEqual(f.read(), files["C/Big"])
        self.assertFalse(os.path.exists(os.path.join(out, "C", "Readme")))

    def test_names_a_host_cannot_have(self):
        """Aztec C 3.20a's volume is called "Aztec C68K  3.20a  2/27/86"."""
        v, files = mkimage.sample(ffs=False, name="Tools 2/27/86")
        v.file(v.root, "..", b"dots")
        img = self.write("ofs.adf", v.build())
        out = os.path.join(self.d, "out")
        rc, _, se = run("extract", img, out)
        self.assertEqual(rc, 0, se)
        root = os.path.join(out, "Tools 2_27_86")
        with open(os.path.join(root, "C", "Big"), "rb") as f:
            self.assertEqual(f.read(), files["C/Big"])
        with open(os.path.join(root, "__"), "rb") as f:
            self.assertEqual(f.read(), b"dots")
        self.assertEqual(os.listdir(out), ["Tools 2_27_86"])

    def test_non_dos_disk(self):
        img = self.write("game.adf", b"\0\0\0\0" + bytes(901116))
        rc, so, _ = run("info", img)
        self.assertEqual(rc, 0)
        self.assertIn("boots its own code", so)
        rc, _, se = run("extract", img, os.path.join(self.d, "x"))
        self.assertNotEqual(rc, 0)
        self.assertIn("boots its own code", se)


if __name__ == "__main__":
    unittest.main()
