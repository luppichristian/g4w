import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "benchmarks" / "harness"))
from stock_baseline import extract_patch, summarize, parse_primitives, prompt_for


class StockBaselineTests(unittest.TestCase):
    def test_prompt_explicitly_names_editable_sources(self):
        with tempfile.TemporaryDirectory() as temp:
            path = pathlib.Path(temp)
            (path / "budget.c").write_text("int x;\n", encoding="utf-8")
            (path / "budget.h").write_text("int y;\n", encoding="utf-8")
            prompt = prompt_for({"prompt": "fix it", "sources": ["budget.c"]}, path)
            self.assertIn("Editable files: budget.c", prompt)
            self.assertIn("File: budget.h", prompt)

    def test_extracts_only_complete_patch_for_allowed_files(self):
        patch = "diff --git a/budget.c b/budget.c\n--- a/budget.c\n+++ b/budget.c\n@@ -1 +1 @@\n-old\n+new\n"
        self.assertEqual(extract_patch(("```diff\n" + patch + "```\n [end of text]\n").encode(), ["budget.c"]), patch)
        self.assertIsNone(extract_patch(patch.encode(), ["budget.c"]))
        self.assertIsNone(extract_patch((patch + "\n [end of text]\n").encode(), ["other.c"]))
        self.assertIsNone(extract_patch((patch.replace("b/budget.c", "b/../../outside") + "\n [end of text]\n").encode(), ["budget.c"]))
        self.assertIsNone(extract_patch((patch + "\n [end of text]\n").encode(), ["budget.c", "budget.c"]))

    def test_summary_counts_failures_and_missing_trials(self):
        attempts = [{"task": "a", "outcome": "passed", "wall_seconds": 2.0},
                    {"task": "a", "outcome": "format_failed", "wall_seconds": 3.0},
                    {"task": "b", "outcome": "timed_out", "wall_seconds": 9.0}]
        result = summarize(attempts, ["a", "b"], 2)
        self.assertEqual(result["tasks"]["a"]["passed"], 1)
        self.assertEqual(result["tasks"]["b"]["missing"], 1)
        self.assertFalse(result["minimum_useful"])

    def test_primitive_parser_requires_all_successful_samples(self):
        warm = "WARMUP index=0 status=0 render_ms=0.1 tokenize_ms=0.2 generate_ms=1.0 prompt_tokens=32 output_bytes=27 working_set=1 peak_working_set=2 correct=1\n"
        samples = "".join(warm.replace("WARMUP index=0", f"SAMPLE index={i}") for i in range(1, 6))
        data = ("OPEN status=0 milliseconds=10.0\n" + warm + samples + "SUMMARY samples=5 failures=0\n").encode()
        parsed = parse_primitives(data)
        self.assertEqual(len(parsed["samples"]), 5)
        self.assertEqual(parsed["open_ms"], 10.0)
        with self.assertRaises(ValueError):
            parse_primitives(data.replace(b"SAMPLE index=5", b"SAMPLE index=4"))


if __name__ == "__main__":
    unittest.main()
