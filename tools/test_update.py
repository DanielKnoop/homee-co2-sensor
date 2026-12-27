import unittest
from update_homee import URL, update


class ReleaseTests(unittest.TestCase):
    def test_numeric_version_order(self):
        self.assertEqual(update(URL + "v0.4.9", "v0.4.10"), URL + "v0.4.10")

    def test_no_downgrade(self):
        for tag in ["v0.4.0", "v0.4.1"]:
            self.assertEqual(update(URL + "v0.4.1", tag), URL + "v0.4.1")

    def test_unexpected_tag_or_config(self):
        for tag in ["v0.5.0-rc.1", "main", "v0.5.0\nother"]:
            with self.assertRaises(ValueError):
                update(URL + "v0.4.1", tag)
        with self.assertRaises(ValueError):
            update("", "v0.5.0")
