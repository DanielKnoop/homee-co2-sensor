import unittest
from update_homee import PACKAGE, update


class ReleaseTests(unittest.TestCase):
    def test_numeric_version_order(self):
        self.assertEqual(update(PACKAGE + "0.4.9", "0.4.10"), PACKAGE + "0.4.10")

    def test_no_downgrade(self):
        for latest in ["0.4.0", "0.4.1"]:
            self.assertEqual(update(PACKAGE + "0.4.1", latest), PACKAGE + "0.4.1")

    def test_unexpected_version_or_config(self):
        for latest in ["0.5.0-rc.1", "main", "0.5.0\nother"]:
            with self.assertRaises(ValueError):
                update(PACKAGE + "0.4.1", latest)
        with self.assertRaises(ValueError):
            update("", "0.5.0")
