import sqlite3
import subprocess
import sys
import tempfile
import unittest
from contextlib import closing
from pathlib import Path

CHECKER = Path(__file__).resolve().parents[2] / "benchmarks/inference/check_wddm_trace.py"


class WddmTraceCheckTests(unittest.TestCase):
    def run_checker(self, path):
        return subprocess.run([sys.executable, str(CHECKER), str(path)], text=True, capture_output=True, check=False)

    def test_missing_tables_are_not_a_capture(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "empty.sqlite"
            sqlite3.connect(path).close()
            result = self.run_checker(path)
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("missing", result.stdout)

    def test_only_real_matching_events_count(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "trace.sqlite"
            with closing(sqlite3.connect(path)) as db, db:
                db.executescript("""
                    CREATE TABLE ETW_EVENTS(typeId INTEGER, timestamp INTEGER, globalTid INTEGER, data TEXT);
                    CREATE TABLE GENERIC_EVENT_TYPES(typeId INTEGER, etwProviderNameId INTEGER, etwTaskNameId INTEGER, etwEventId INTEGER);
                    CREATE TABLE StringIds(id INTEGER, value TEXT);
                    INSERT INTO StringIds VALUES(1, 'Microsoft-Windows-DxgKrnl'), (2, 'VidMmProcessUsageChange'),
                                                (3, 'Other-Provider'), (4, 'UnrelatedTask');
                    INSERT INTO GENERIC_EVENT_TYPES VALUES(10, 1, 2, 0), (11, 3, 2, 0), (12, 1, 4, 0);
                    INSERT INTO ETW_EVENTS VALUES(11, 1, 1, '{}'), (12, 2, 1, '{}');
                """)
            result = self.run_checker(path)
            self.assertNotEqual(result.returncode, 0)
            with closing(sqlite3.connect(path)) as db, db:
                db.execute("INSERT INTO ETW_EVENTS VALUES(10, 3, 1, '{}')")
            result = self.run_checker(path)
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertIn("VidMmProcessUsageChange=1", result.stdout)
            self.assertIn("unqualified", result.stdout)


if __name__ == "__main__":
    unittest.main()
