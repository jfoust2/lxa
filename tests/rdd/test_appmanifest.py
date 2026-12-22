"""The per-application manifest keeps what a program was missing across runs."""
import json
import os
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "tools"))
from rdd import appmanifest  # noqa: E402

RUN1 = {"schema": "lxa-missing/1", "missing": [
    {"kind": "library", "name": "rexxapp.library", "a": 0, "b": 0, "count": 1, "task": "Lightwave.FP",
     "text": "library rexxapp.library not found"},
    {"kind": "font-size", "name": "topaz.font", "a": 11, "b": 9, "count": 4, "task": "PDraw",
     "text": "font topaz.font size 11 not found, size 9 used"},
    {"kind": "library", "name": "vilintuisup.library", "a": 0, "b": 0, "count": 1, "task": "Lightwave.FP",
     "text": "library vilintuisup.library not found"},
]}


class Merge(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.mkdtemp()
        self.path = os.path.join(self.dir, "app.json")

    def items(self):
        with open(self.path, encoding="utf-8") as f:
            return {i["name"]: i for i in json.load(f)["missing"]}

    def test_first_run_adds_open_items(self):
        news = appmanifest.merge_file(self.path, RUN1, today="2026-12-22")
        self.assertEqual(len(news), 3)
        i = self.items()
        self.assertEqual(i["rexxapp.library"]["status"], "open")
        self.assertEqual(i["topaz.font"]["wanted"], 11)
        self.assertEqual(i["topaz.font"]["found"], 9)
        self.assertEqual(i["rexxapp.library"]["first_seen"], "2026-12-22")
        self.assertTrue(i["rexxapp.library"]["seen_last_run"])

    def test_second_run_counts_and_keeps_decisions(self):
        appmanifest.merge_file(self.path, RUN1, today="2026-12-22")
        m = appmanifest.load(self.path)
        appmanifest.set_status(m, "vilintuisup.library", "ignored", "optional")
        m["name"] = "LightWave"
        appmanifest.save(self.path, m)
        run2 = {"missing": [RUN1["missing"][2]]}
        news = appmanifest.merge_file(self.path, run2, today="2026-12-23")
        self.assertEqual(news, [])
        i = self.items()
        self.assertEqual(i["vilintuisup.library"]["status"], "ignored")
        self.assertEqual(i["vilintuisup.library"]["note"], "optional")
        self.assertEqual(i["vilintuisup.library"]["runs"], 2)
        self.assertEqual(i["vilintuisup.library"]["last_seen"], "2026-12-23")
        # not asked for: still open, but flagged
        self.assertEqual(i["rexxapp.library"]["status"], "open")
        self.assertFalse(i["rexxapp.library"]["seen_last_run"])
        with open(self.path, encoding="utf-8") as f:
            self.assertEqual(json.load(f)["name"], "LightWave")

    def test_resolved_item_missing_again_is_reopened(self):
        appmanifest.merge_file(self.path, RUN1)
        m = appmanifest.load(self.path)
        appmanifest.set_status(m, "rexxapp.library", "resolved")
        appmanifest.save(self.path, m)
        news = appmanifest.merge_file(self.path, RUN1)
        self.assertEqual([n["name"] for n in news], ["rexxapp.library"])
        self.assertEqual(self.items()["rexxapp.library"]["status"], "open")

    def test_font_sizes_are_separate_items(self):
        run = {"missing": [dict(RUN1["missing"][1]), dict(RUN1["missing"][1], a=13)]}
        appmanifest.merge_file(self.path, run)
        with open(self.path, encoding="utf-8") as f:
            self.assertEqual(len(json.load(f)["missing"]), 2)

    def test_pylxa_records_merge_too(self):
        # Lxa.missing() gives numeric kinds
        run = [{"kind": 7, "name": "garnet.font", "a": 16, "b": 0, "text": "font garnet.font size 16 not found",
                "task": "x", "count": 1}]
        appmanifest.merge_file(self.path, run)
        self.assertEqual(self.items()["garnet.font"]["kind"], "font")

    def test_describe_lists_open_first(self):
        appmanifest.merge_file(self.path, RUN1)
        m = appmanifest.load(self.path)
        appmanifest.set_status(m, "rexxapp.library", "ignored")
        lines = appmanifest.describe(m)
        self.assertTrue(lines[0].startswith("open"))
        self.assertTrue(lines[-1].startswith("ignored"))


if __name__ == "__main__":
    unittest.main()
