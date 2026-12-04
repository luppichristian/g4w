"""Deterministic-corpus contract; never runs candidate code."""

import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

HERE = pathlib.Path(__file__).resolve().parent
GENERATOR = HERE / "create_corpus.py"


class CorpusTest(unittest.TestCase):
    def test_creation_is_reproducible_and_lineages_are_disjoint(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = pathlib.Path(temporary)
            manifests = []
            for name in ("one", "two"):
                result = subprocess.run(
                    [sys.executable, str(GENERATOR), "--output", str(root / name)],
                    check=True, capture_output=True, text=True,
                )
                self.assertEqual(result.returncode, 0)
                manifests.append(json.loads((root / name / "manifest.json").read_text()))
            self.assertEqual(manifests[0], manifests[1])
            tasks = manifests[0]["tasks"]
            self.assertEqual({t["split"] for t in tasks}, {"development", "validation", "blind"})
            self.assertEqual(len({t["repository"] for t in tasks}), len(tasks))
            self.assertEqual(len({t["family"] for t in tasks}), len(tasks))
            self.assertEqual(len({t["lineage"] for t in tasks}), len(tasks))
            self.assertTrue(any(t["scenario"] == "harmful-split" for t in tasks))
            self.assertTrue(any(t["scenario"] == "deep-planning" for t in tasks))
            for task in tasks:
                self.assertIn("expected_baseline", task)
                self.assertTrue(task["oracle"])
                self.assertTrue(task["snapshot_sha256"])
                for name in ("one", "two"):
                    repository = root / name / task["repository"]
                    revision = subprocess.check_output(
                        ["git", "-C", str(repository), "rev-parse", "HEAD"], text=True,
                    ).strip()
                    self.assertEqual(revision, task["revision"])
                    status = subprocess.check_output(
                        ["git", "-C", str(repository), "status", "--porcelain"], text=True,
                    )
                    self.assertEqual(status, "")
                    task_file = repository / "TASK.txt"
                    original = task_file.read_bytes()
                    task_file.write_bytes(b"temporary edit\n")
                    subprocess.run(["git", "-C", str(repository), "reset", "--hard", revision],
                                   check=True, stdout=subprocess.DEVNULL)
                    self.assertEqual(task_file.read_bytes(), original)

    def test_refuses_existing_destination(self):
        with tempfile.TemporaryDirectory() as temporary:
            result = subprocess.run(
                [sys.executable, str(GENERATOR), "--output", temporary],
                capture_output=True, text=True,
            )
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("already exists", result.stderr)


if __name__ == "__main__":
    unittest.main()
