import csv
import tempfile
import unittest
from pathlib import Path

from main import ValidationError, validate_roads_csv

HEADER = "id,from,to,distance_km,speed_kmh,capacity_vehicles_per_hour,volume_vehicles_per_hour,signal_delay_seconds\n"
VALID_ROW = "R-1,A,B,1.2,40,1200,500,12\n"


class ValidateRoadsCsvTests(unittest.TestCase):
    def write_csv(self, content):
        temporary = tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", newline="", suffix=".csv", delete=False
        )
        with temporary:
            temporary.write(content)
        self.addCleanup(Path(temporary.name).unlink, missing_ok=True)
        return temporary.name

    def test_valid_file(self):
        path = self.write_csv(HEADER + VALID_ROW)
        self.assertEqual(validate_roads_csv(path), 1)

    def test_rejects_incorrect_header(self):
        path = self.write_csv("id,from,to\nR-1,A,B\n")
        with self.assertRaisesRegex(ValidationError, "header"):
            validate_roads_csv(path)

    def test_rejects_duplicate_road_ids(self):
        path = self.write_csv(HEADER + VALID_ROW + VALID_ROW)
        with self.assertRaisesRegex(ValidationError, "duplicate road id"):
            validate_roads_csv(path)

    def test_rejects_non_finite_values(self):
        path = self.write_csv(HEADER + "R-1,A,B,1.2,40,1200,NaN,12\n")
        with self.assertRaisesRegex(ValidationError, "finite number"):
            validate_roads_csv(path)

    def test_rejects_negative_delay(self):
        path = self.write_csv(HEADER + "R-1,A,B,1.2,40,1200,500,-1\n")
        with self.assertRaisesRegex(ValidationError, "must not be negative"):
            validate_roads_csv(path)

    def test_rejects_self_loop(self):
        path = self.write_csv(HEADER + "R-1,A,A,1.2,40,1200,500,12\n")
        with self.assertRaisesRegex(ValidationError, "itself"):
            validate_roads_csv(path)

    def test_rejects_empty_data(self):
        path = self.write_csv(HEADER)
        with self.assertRaisesRegex(ValidationError, "no road records"):
            validate_roads_csv(path)

    def test_rejects_extra_columns(self):
        path = self.write_csv(HEADER + "R-1,A,B,1.2,40,1200,500,12,extra\n")
        with self.assertRaisesRegex(ValidationError, "exactly 8 columns"):
            validate_roads_csv(path)

    def test_accepts_quoted_road_identifier(self):
        path = self.write_csv(HEADER + '"R,1",A,B,1.2,40,1200,500,12\\n')
        self.assertEqual(validate_roads_csv(path), 1)

    def test_rejects_malformed_quoted_field(self):
        path = self.write_csv(HEADER + 'R-1,"A,B,1.2,40,1200,500,12\\n')
        with self.assertRaises(csv.Error):
            validate_roads_csv(path)

    def test_rejects_missing_columns(self):
        path = self.write_csv(HEADER + 'R-1,A,B,1.2,40,1200,500\\n')
        with self.assertRaisesRegex(ValidationError, "exactly 8 columns"):
            validate_roads_csv(path)


if __name__ == "__main__":
    unittest.main()
