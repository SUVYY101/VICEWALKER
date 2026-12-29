import importlib.util
import json
import os
from pathlib import Path
import unittest
from convert import convert

HERE = Path(__file__).resolve().parent

def load(name):
    return json.loads((HERE/name).read_text(encoding="utf-8"))

class InterchangeTests(unittest.TestCase):
    def setUp(self):
        self.project = load("two_rooms.json")
        self.placement = load("placement.json")

    def test_geometry_and_links(self):
        result, warnings = convert(self.project, "two_rooms", self.placement)
        self.assertFalse(warnings)
        self.assertEqual(result["rooms"][0], {"low":[6,18,30],"high":[10,22,33]})
        self.assertEqual(result["openings"][1], {"room":0,"to":1,"side":"east","low":[10,19.4,30],"high":[10,20.6,32.2]})
        self.assertEqual(result["items"][0]["position"], [12,20,30])

    def test_reject_rotation(self):
        self.project["interiors"][0]["world"][0] = 0
        with self.assertRaises(ValueError):
            convert(self.project, "two_rooms", self.placement)

    def test_reject_nonrectangular_portal(self):
        self.project["interiors"][0]["portals"][0]["vertices"][2][1] = 0.3
        with self.assertRaises(ValueError):
            convert(self.project, "two_rooms", self.placement)

    def test_reject_sets(self):
        self.project["items"][0]["entitySet"] = "night"
        with self.assertRaises(ValueError):
            convert(self.project, "two_rooms", self.placement)

    def test_saved_example(self):
        result, _ = convert(self.project, "two_rooms", self.placement)
        self.assertEqual(result, load("expected.json"))

    def test_unmapped_collision_is_reported(self):
        self.project["collisions"].append({"interior":"two_rooms"})
        _, warnings = convert(self.project, "two_rooms", self.placement)
        self.assertTrue(any("collision" in w for w in warnings))

    def test_upstream_validator(self):
        path = os.environ.get("VI_INTERIORS_CHECKER")
        if not path:
            self.skipTest("set VI_INTERIORS_CHECKER to upstream check_interiors.py")
        spec = importlib.util.spec_from_file_location("upstream_checker", path)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        result, _ = convert(self.project, "two_rooms", self.placement)
        self.assertEqual(module.problems_of("two_rooms", result), [])
        result["items"][0]["rotation"] = [0,0,0,0]
        self.assertTrue(module.problems_of("two_rooms", result))

if __name__ == "__main__":
    unittest.main()
