import json
import os
import pathlib
import sys
import tempfile
import ctypes
import threading
import time
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "benchmarks" / "harness"))
from trace_run import TraceRecorder


class TraceTests(unittest.TestCase):
    def test_records_success_failure_timeout_and_spawn_failure(self):
        with tempfile.TemporaryDirectory() as temp:
            run = pathlib.Path(temp) / "run"
            recorder = TraceRecorder(run, {"fixture_revision": "fixture-123", "model": "none", "backend": "none"}, pathlib.Path(os.environ["G4W_TRACE_EXEC"]))
            ok = recorder.command("ok", [sys.executable, "-c", "print('pass')"], pathlib.Path(temp), "root", 5)
            fail = recorder.command("fail", [sys.executable, "-c", "import sys; sys.exit(7)"], pathlib.Path(temp), ok["operation_id"], 5)
            timed = recorder.command("timeout", [sys.executable, "-c", "import time; time.sleep(10)"], pathlib.Path(temp), "root", 0.1)
            missing = recorder.command("missing", [str(pathlib.Path(temp) / "missing-executable")], pathlib.Path(temp), "root", 5)
            self.assertEqual((ok["outcome"], ok["exit_code"]), ("exited", 0))
            self.assertEqual((fail["outcome"], fail["exit_code"]), ("exited", 7))
            self.assertEqual(timed["outcome"], "timed_out")
            self.assertEqual(missing["outcome"], "launch_failed")
            records = [json.loads(line) for line in (run / "events.jsonl").read_text(encoding="utf-8").splitlines()]
            self.assertEqual(len(records), 8)
            self.assertEqual([r["phase"] for r in records], ["started", "finished"] * 4)
            self.assertEqual(records[3]["parent_operation_id"], ok["operation_id"])
            self.assertGreaterEqual(records[1]["wall_seconds"], 0)
            self.assertEqual(json.loads((run / "run.json").read_text(encoding="utf-8"))["fixture_revision"], "fixture-123")
            self.assertIn(b"pass", (run / ok["output_file"]).read_bytes())
            with self.assertRaises(FileExistsError):
                TraceRecorder(run, {}, pathlib.Path(os.environ["G4W_TRACE_EXEC"]))

    def test_timeout_terminates_descendant(self):
        kernel = ctypes.WinDLL("kernel32", use_last_error=True)
        kernel.OpenProcess.argtypes = [ctypes.c_ulong, ctypes.c_int, ctypes.c_ulong]
        kernel.OpenProcess.restype = ctypes.c_void_p
        kernel.WaitForSingleObject.argtypes = [ctypes.c_void_p, ctypes.c_ulong]
        kernel.WaitForSingleObject.restype = ctypes.c_ulong
        kernel.TerminateProcess.argtypes = [ctypes.c_void_p, ctypes.c_uint]
        kernel.CloseHandle.argtypes = [ctypes.c_void_p]
        with tempfile.TemporaryDirectory() as temp:
            marker = pathlib.Path(temp) / "pid.txt"
            recorder = TraceRecorder(pathlib.Path(temp) / "run", {"model": "none", "backend": "none"}, pathlib.Path(os.environ["G4W_TRACE_EXEC"]))
            held = []
            def observe():
                for _ in range(300):
                    try:
                        pid = int(marker.read_text(encoding="ascii"))
                        handle = kernel.OpenProcess(0x00100001, False, pid)
                        if handle:
                            held.append(handle)
                            return
                    except (OSError, ValueError):
                        pass
                    time.sleep(0.01)
            observer = threading.Thread(target=observe)
            observer.start()
            script = ("import pathlib,subprocess,sys,time; "
                      "p=subprocess.Popen([sys.executable,'-c','import time;time.sleep(30)']); "
                      "pathlib.Path(sys.argv[1]).write_text(str(p.pid)); time.sleep(30)")
            try:
                result = recorder.command("tree", [sys.executable, "-c", script, str(marker)], pathlib.Path(temp), "root", 1.5)
                observer.join()
                self.assertEqual(result["outcome"], "timed_out")
                self.assertTrue(held, "did not obtain a handle to the fixture descendant")
                self.assertEqual(kernel.WaitForSingleObject(held[0], 5000), 0)
            finally:
                observer.join()
                for handle in held:
                    if kernel.WaitForSingleObject(handle, 0) != 0:
                        kernel.TerminateProcess(handle, 1)
                        kernel.WaitForSingleObject(handle, 5000)
                    kernel.CloseHandle(handle)


if __name__ == "__main__":
    unittest.main()
