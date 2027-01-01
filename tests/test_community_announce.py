import importlib.util
from pathlib import Path
import unittest

spec = importlib.util.spec_from_file_location(
    "announce", Path(__file__).resolve().parents[1] / "tools/community_announce.py")
announce = importlib.util.module_from_spec(spec)
spec.loader.exec_module(announce)


class AnnouncementTests(unittest.TestCase):
    def setUp(self):
        self.repo = {"full_name": "owner/repo", "default_branch": "main"}

    def test_release(self):
        p = announce.embed_payload("release", {"repository": self.repo, "release": {
            "tag_name": "v1", "body": "Changes", "html_url": "https://example.com/release"}})
        self.assertIn("v1", p["embeds"][0]["title"])
        self.assertIn("image", p["embeds"][0])
        self.assertEqual(p["allowed_mentions"]["parse"], [])

    def test_pr(self):
        p = announce.embed_payload("pull_request", {"repository": self.repo, "pull_request": {
            "number": 4, "title": "Fix", "body": "x" * 5000, "html_url": "https://example.com/pr"}})
        self.assertIn("#4", p["embeds"][0]["title"])
        self.assertNotIn("image", p["embeds"][0])
        self.assertLess(len(p["embeds"][0]["description"]), 4096)


if __name__ == "__main__":
    unittest.main()
