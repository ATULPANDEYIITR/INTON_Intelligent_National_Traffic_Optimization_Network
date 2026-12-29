"""Tests for the optional INTON data-quality audit package."""

import contextlib
import csv
import io
import json
import tempfile
import unittest
from pathlib import Path

from inton_quality.audit import audit_roads_csv, main
from main import ValidationError

HEADER = (
    "id,from,to,distance_km,speed_kmh,capacity_vehicles_per_hour,"
    "volume_vehicles_per_hour,signal_delay_seconds\n"
)


class DataQualityAuditTests(unittest.TestCase):
    def write_csv(self, rows):
        temporary = tempfile.NamedTemporaryFile(
            mode="w", encoding="utf-8", newline="", suffix=".csv", delete=False
        )
        with temporary:
            temporary.write(HEADER)
            temporary.write(rows)
        path = Path(temporary.name)
        self.addCleanup(path.unlink, missing_ok=True)
        return path

    def test_profiles_clean_network_without_warnings(self):
        path = self.write_csv(
            "R-AB,A,B,1.0,50,1000,500,10\n"
            "R-BC,B,C,2.0,60,1200,600,20\n"
        )
        report = audit_roads_csv(path)
        self.assertEqual(report.road_count, 2)
        self.assertEqual(report.intersection_count, 3)
        self.assertEqual(report.directed_corridor_count, 2)
        self.assertEqual(report.warning_count, 0)
        self.assertEqual(report.error_count, 0)
        speed_profile = report.profiles["speed_kmh"]
        self.assertEqual(speed_profile["minimum"], 50.0)
        self.assertEqual(speed_profile["median"], 55.0)
        self.assertEqual(speed_profile["p95_nearest_rank"], 60.0)

    def test_flags_high_vc_and_dominant_signal_delay(self):
        path = self.write_csv("R-HOT,A,B,1.0,100,100,250,600\n")
        report = audit_roads_csv(path)
        codes = {finding.code for finding in report.findings}
        self.assertIn("high_volume_capacity_ratio", codes)
        self.assertIn("dominant_signal_delay_share", codes)
        self.assertIn("large_signal_delay_value", codes)
        self.assertGreaterEqual(report.warning_count, 2)

    def test_reports_parallel_directed_segments_as_information(self):
        path = self.write_csv(
            "R-1,A,B,1,50,1000,300,10\n"
            "R-2,A,B,1.2,45,900,400,12\n"
        )
        report = audit_roads_csv(path)
        finding = next(
            item for item in report.findings
            if item.code == "parallel_directed_segments"
        )
        self.assertEqual(finding.severity, "info")
        self.assertEqual(finding.count, 1)
        self.assertEqual(set(finding.road_ids), {"R-1", "R-2"})

    def test_identifiers_with_outer_whitespace_are_flagged(self):
        path = self.write_csv(" R-1 , A ,B,1,50,1000,300,10\n")
        report = audit_roads_csv(path)
        self.assertIn(
            "padded_identifiers", {finding.code for finding in report.findings}
        )

    def test_multiline_csv_field_is_incompatible_with_cpp_line_parser(self):
        path = self.write_csv('R-1,A,B,1,50,1000,300,"10\n"\n')
        report = audit_roads_csv(path)
        finding = next(
            item for item in report.findings if item.code == "multiline_csv_fields"
        )
        self.assertEqual(finding.severity, "error")
        self.assertEqual(report.error_count, 1)

    def test_python_numeric_underscore_is_not_cpp_compatible(self):
        path = self.write_csv("R-1,A,B,1_000,50,1000,300,10\n")
        report = audit_roads_csv(path)
        self.assertIn(
            "cpp_numeric_literal_mismatch",
            {finding.code for finding in report.findings},
        )

    def test_strict_csv_reader_rejects_malformed_quoted_field(self):
        path = self.write_csv('R-1,"A"x,B,1,50,1000,300,10\n')
        with self.assertRaises(csv.Error):
            audit_roads_csv(path)

    def test_schema_invalid_input_uses_existing_validator(self):
        path = self.write_csv("R-1,A,B,1,50,1000,NaN,10\n")
        with self.assertRaises(ValidationError):
            audit_roads_csv(path)

    def test_detects_finite_columns_that_overflow_cpp_travel_time(self):
        path = self.write_csv(
            "R-HUGE,A,B,1e308,1e-300,1,0,0\n"
        )
        report = audit_roads_csv(path)
        self.assertIn(
            "non_finite_estimated_travel_time",
            {finding.code for finding in report.findings},
        )
        self.assertEqual(report.error_count, 1)

    def test_thresholds_must_be_valid(self):
        path = self.write_csv("R-1,A,B,1,50,1000,300,10\n")
        with self.assertRaisesRegex(ValueError, "greater than zero"):
            audit_roads_csv(path, vc_warning_threshold=0)
        with self.assertRaisesRegex(ValueError, "interval"):
            audit_roads_csv(path, signal_delay_share_warning_threshold=1.5)

    def test_json_output_is_machine_readable_and_deterministic(self):
        path = self.write_csv("R-1,A,B,1,50,1000,300,10\n")
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            exit_code = main([str(path), "--format", "json"])
        payload = json.loads(output.getvalue())
        self.assertEqual(exit_code, 0)
        self.assertEqual(payload["road_count"], 1)
        self.assertIn("volume_capacity_ratio", payload["profiles"])

    def test_fail_on_warning_returns_distinct_exit_code(self):
        path = self.write_csv("R-HOT,A,B,1,100,100,250,600\n")
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            exit_code = main([str(path), "--fail-on-warning"])
        self.assertEqual(exit_code, 3)
        self.assertIn("high_volume_capacity_ratio", output.getvalue())

    def test_text_output_includes_review_context(self):
        path = self.write_csv("R-1,A,B,1,50,1000,300,10\n")
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            exit_code = main([str(path)])
        self.assertEqual(exit_code, 0)
        self.assertIn("INTON Data Quality Audit", output.getvalue())
        self.assertIn("Numeric profiles:", output.getvalue())


if __name__ == "__main__":
    unittest.main()
