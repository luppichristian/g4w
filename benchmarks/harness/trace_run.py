"""Append-only observations for trusted, local evaluation commands.

This utility does not sandbox commands or authenticate their output. Each run
directory is new and caller-owned; command output is retained as raw bytes.
"""

import datetime
import hashlib
import json
import os
import pathlib
import platform
import math
import shutil
import subprocess
import time
import uuid


def utc_now():
    return datetime.datetime.now(datetime.timezone.utc).isoformat()


class TraceRecorder:
    def __init__(self, directory, metadata, runner):
        self.runner = pathlib.Path(runner).resolve(strict=True)
        runner_hash = hashlib.sha256()
        with self.runner.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                runner_hash.update(block)
        self.directory = pathlib.Path(directory)
        self.directory.mkdir(parents=True, exist_ok=False)
        manifest = {**metadata, "trace_version": 1, "created_utc": utc_now(),
                    "platform": platform.platform(), "python": platform.python_version(),
                    "runner_sha256": runner_hash.hexdigest()}
        with (self.directory / "run.json").open("x", encoding="utf-8", newline="\n") as stream:
            json.dump(manifest, stream, indent=2, sort_keys=True)
            stream.write("\n")
            stream.flush()
            os.fsync(stream.fileno())
        self.events = self.directory / "events.jsonl"

    def _append(self, event):
        with self.events.open("a", encoding="utf-8", newline="\n") as stream:
            stream.write(json.dumps(event, sort_keys=True) + "\n")
            stream.flush()
            os.fsync(stream.fileno())

    def command(self, label, arguments, cwd, parent_operation_id, timeout_seconds):
        if not arguments or timeout_seconds <= 0 or timeout_seconds > 4294967:
            raise ValueError("a command and positive timeout are required")
        op = uuid.uuid4().hex
        output_file = op + ".log"
        shared = {"operation_id": op, "parent_operation_id": parent_operation_id,
                  "label": label, "command": [str(arg) for arg in arguments],
                  "cwd": str(pathlib.Path(cwd).resolve()), "output_file": output_file}
        self._append({**shared, "phase": "started", "time_utc": utc_now()})
        started = time.monotonic()
        outcome, exit_code, error, truncated = "runner_failed", None, None, False
        output_path = self.directory / output_file
        executable = shutil.which(shared["command"][0]) or shared["command"][0]
        try:
            bridge = subprocess.run([str(self.runner), executable, subprocess.list2cmdline(shared["command"]),
                                     shared["cwd"], str(max(1, math.ceil(timeout_seconds * 1000))), str(output_path)],
                                    capture_output=True, text=True, timeout=timeout_seconds + 30, check=False)
            if bridge.returncode != 0:
                error = {"bridge_exit": bridge.returncode}
            else:
                observed = json.loads(bridge.stdout)
                truncated = bool(observed["truncated"])
                if observed["status"]:
                    error = {"status": observed["status"], "winerror": observed["native_error"]}
                    outcome = "launch_failed" if observed["native_error"] in (2, 3) else "runner_failed"
                else:
                    outcome = {0: "exited", 1: "timed_out", 2: "cancelled"}[observed["outcome"]]
                    if outcome == "exited":
                        exit_code = observed["exit_code"]
        except (OSError, ValueError, KeyError, subprocess.TimeoutExpired) as exc:
            error = {"type": type(exc).__name__, "errno": getattr(exc, "errno", None),
                     "winerror": getattr(exc, "winerror", None)}
        if not output_path.exists():
            output_path.touch(exist_ok=False)
        finished = {**shared, "phase": "finished", "time_utc": utc_now(),
                    "outcome": outcome, "exit_code": exit_code, "error": error,
                    "wall_seconds": time.monotonic() - started,
                    "output_bytes": output_path.stat().st_size, "output_truncated": truncated,
                    "cpu_seconds": None, "peak_memory_bytes": None,
                    "resource_note": "CPU and peak memory were not measured",
                    "timeout_cleanup": ("owned job terminated and root reaped" if outcome == "timed_out"
                                        else "unconfirmed" if outcome == "runner_failed" else "not applicable")}
        self._append(finished)
        return finished
