"""Record repeated process startup and warm-model primitive timings."""

import argparse
import json
import pathlib
import statistics
import sys

from stock_baseline import file_hash, parse_primitives, save_json
from trace_run import TraceRecorder

ROOT = pathlib.Path(__file__).resolve().parents[2]
PROTOCOL = ROOT / "benchmarks" / "inference" / "p0_primitive_protocol.json"


def run(output, model, probe, runner):
    protocol = json.loads(PROTOCOL.read_text(encoding="utf-8"))
    if file_hash(model) != protocol["model_sha256"] or file_hash(probe) != protocol["probe_sha256"]:
        raise ValueError("model or primitive probe does not match the fixed protocol")
    output = pathlib.Path(output).resolve()
    output.mkdir(parents=True, exist_ok=False)
    recorder = TraceRecorder(output / "trace", {
        "protocol_sha256": file_hash(PROTOCOL), "model_sha256": protocol["model_sha256"],
        "backend_commit": protocol["backend_commit"], "probe_sha256": protocol["probe_sha256"],
        "limitations": protocol["limitations"],
    }, runner)
    trials = []
    for index in range(protocol["process_trials"]):
        observed = recorder.command("primitive:" + str(index + 1), [str(probe), str(model)], ROOT,
                                    "root", protocol["timeout_seconds"])
        row = {"trial": index + 1, "operation_id": observed["operation_id"],
               "outcome": observed["outcome"], "wall_seconds": observed["wall_seconds"]}
        if observed["outcome"] == "exited" and observed["exit_code"] == 0 and not observed["output_truncated"]:
            try:
                row["measurements"] = parse_primitives((recorder.directory / observed["output_file"]).read_bytes())
                row["outcome"] = "passed"
            except (OSError, ValueError, KeyError) as error:
                row["outcome"] = "invalid_output"
                row["error"] = type(error).__name__
        trials.append(row)
        save_json(output / "trials.json", trials)
        print(f"primitive process {index + 1}: {row['outcome']}", flush=True)
    passing = [row["measurements"] for row in trials if row["outcome"] == "passed"]
    summary = {"trials": len(trials), "passed": len(passing),
               "open_ms": [row["open_ms"] for row in passing],
               "generate_ms": [sample["generate_ms"] for row in passing for sample in row["samples"]],
               "peak_working_set_bytes": [max(sample["peak_working_set"] for sample in row["samples"]) for row in passing]}
    summary["median_generate_ms"] = statistics.median(summary["generate_ms"]) if summary["generate_ms"] else None
    save_json(output / "summary.json", summary)
    return len(passing) == protocol["process_trials"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("output", "model", "probe", "runner"):
        parser.add_argument("--" + name, type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        return 0 if run(args.output, args.model.resolve(strict=True), args.probe.resolve(strict=True),
                        args.runner.resolve(strict=True)) else 1
    except (OSError, ValueError, KeyError) as error:
        print(f"primitive baseline stopped: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
