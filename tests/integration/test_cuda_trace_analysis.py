"""Exercise transfer accounting without requiring a GPU or a real trace."""
import importlib.util
import contextlib
import pathlib
import sqlite3
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location(
    "trace_analysis", ROOT / "benchmarks/inference/analyze_cuda_trace.py"
)
analysis = importlib.util.module_from_spec(spec)
spec.loader.exec_module(analysis)


class TraceAnalysisTest(unittest.TestCase):
    def test_counts_only_after_first_kernel_and_rejects_unknown_kind(self):
        with tempfile.TemporaryDirectory() as directory:
            path = pathlib.Path(directory) / "trace.sqlite"
            with contextlib.closing(sqlite3.connect(path)) as db:
                db.executescript("""
                    CREATE TABLE CUPTI_ACTIVITY_KIND_KERNEL (start INTEGER);
                    CREATE TABLE CUPTI_ACTIVITY_KIND_MEMCPY (start INTEGER, copyKind INTEGER, bytes INTEGER, srcKind INTEGER, dstKind INTEGER);
                    CREATE TABLE ENUM_CUDA_MEMCPY_OPER (id INTEGER, label TEXT);
                    CREATE TABLE ENUM_CUDA_MEM_KIND (id INTEGER, label TEXT);
                    INSERT INTO CUPTI_ACTIVITY_KIND_KERNEL VALUES (10), (20);
                    INSERT INTO ENUM_CUDA_MEMCPY_OPER VALUES (1, 'Host-to-Device');
                    INSERT INTO ENUM_CUDA_MEM_KIND VALUES (0, 'Pageable'), (2, 'Device');
                    INSERT INTO CUPTI_ACTIVITY_KIND_MEMCPY VALUES (9, 1, 1000, 0, 2), (10, 1, 8, 0, 2), (11, 1, 12, 0, 2);
                """)
                db.commit()
            result = analysis.summarize(path)
            self.assertEqual(result["first_kernel_ns"], 10)
            self.assertEqual(result["kernel_count"], 2)
            self.assertEqual(result["copies"], [{"kind": "Host-to-Device", "count": 2,
                                                 "bytes": 20, "max_bytes": 12}])
            self.assertEqual(result["copy_paths"][0], {"phase": "before_first_kernel",
                "kind": "Host-to-Device", "source": "Pageable", "destination": "Device",
                "count": 1, "bytes": 1000, "max_bytes": 1000})
            with contextlib.closing(sqlite3.connect(path)) as db:
                db.execute("INSERT INTO CUPTI_ACTIVITY_KIND_MEMCPY VALUES (12, 99, 1, 0, 2)")
                db.commit()
            with self.assertRaises(ValueError):
                analysis.summarize(path)
            with contextlib.closing(sqlite3.connect(path)) as db:
                db.execute("DELETE FROM CUPTI_ACTIVITY_KIND_MEMCPY WHERE copyKind = 99")
                db.execute("INSERT INTO CUPTI_ACTIVITY_KIND_MEMCPY VALUES (12, 1, 1, 99, 2)")
                db.commit()
            with self.assertRaises(ValueError):
                analysis.summarize(path)
            with contextlib.closing(sqlite3.connect(path)) as db:
                db.execute("DELETE FROM CUPTI_ACTIVITY_KIND_MEMCPY WHERE srcKind = 99")
                db.execute("INSERT INTO CUPTI_ACTIVITY_KIND_MEMCPY VALUES (12, 1, -1, 0, 2)")
                db.commit()
            with self.assertRaises(ValueError):
                analysis.summarize(path)

    def test_missing_and_empty_traces_fail_closed(self):
        with tempfile.TemporaryDirectory() as directory:
            missing = pathlib.Path(directory) / "missing.sqlite"
            with self.assertRaises(sqlite3.Error):
                analysis.summarize(missing)
            self.assertFalse(missing.exists())
            with contextlib.closing(sqlite3.connect(missing)) as db:
                db.execute("CREATE TABLE CUPTI_ACTIVITY_KIND_KERNEL (start INTEGER)")
                db.execute("CREATE TABLE CUPTI_ACTIVITY_KIND_MEMCPY (start INTEGER, copyKind INTEGER, bytes INTEGER, srcKind INTEGER, dstKind INTEGER)")
                db.commit()
            with self.assertRaises(ValueError):
                analysis.summarize(missing)


if __name__ == "__main__":
    unittest.main()
