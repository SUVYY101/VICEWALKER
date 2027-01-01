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



    def test_manual_channel_routes(self):
        from unittest.mock import patch, MagicMock
        for channel, key in [("release", "RELEASE_WEBHOOK_URL"),
                             ("pull_request", "PR_WEBHOOK_URL")]:
            env = {"GITHUB_EVENT_NAME": "workflow_dispatch",
                   "ANNOUNCEMENT_TEST_CHANNEL": channel,
                   key: "https://example.com/test"}
            response = MagicMock()
            response.__enter__.return_value.status = 204
            with patch.dict(announce.os.environ, env, clear=True), \
                 patch.object(announce.urllib.request, "urlopen", return_value=response) as send:
                announce.main()
                self.assertEqual(send.call_args.args[0].full_url, env[key])
                self.assertIn(b"notification test", send.call_args.args[0].data)

    def test_push(self):
        p = announce.embed_payload("push", {
            "repository": self.repo,
            "compare": "https://example.com/compare",
            "commits": [{"id": "abcdef123", "message": "Fix themes\nDetails"}],
        })
        self.assertIn("1 new commit", p["embeds"][0]["title"])
        self.assertIn("Fix themes", p["embeds"][0]["description"])
        self.assertEqual(p["embeds"][0]["url"], "https://example.com/compare")
if __name__ == "__main__":
    unittest.main()
