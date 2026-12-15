import unittest

from protocol import format_gains, gains_match, parse_gains


class ProtocolTest(unittest.TestCase):
    def test_format(self):
        self.assertEqual(format_gains((12, 0, 0.4)), "12,0,0.4")

    def test_parse_round_trip(self):
        self.assertEqual(parse_gains(" 12, 0 ,0.4"), (12.0, 0.0, 0.4))

    def test_parse_rejects_bad_input(self):
        for text in ["", "1,2", "1,2,3,4", "a,2,3", "-1,0,0", "nan,0,0", "inf,0,0", "1e39,0,0"]:
            with self.subTest(text=text), self.assertRaises(ValueError):
                parse_gains(text)

    def test_match_tolerates_float32_rounding(self):
        self.assertTrue(gains_match((0.4, 0.0, 12.3), (0.4000000060, 0.0, 12.30000019)))
        self.assertFalse(gains_match((0.4, 0.0, 12.3), (0.5, 0.0, 12.3)))


if __name__ == "__main__":
    unittest.main()
