"""Fixture-only stock baseline. Generated code runs as an ordinary host process."""

import argparse
import hashlib
import json
import math
import os
import pathlib
import re
import statistics
import sys

from trace_run import TraceRecorder

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]
PROTOCOL = HERE / "p0_stock_protocol.json"


def parse_primitives(data):
    text = data.decode("ascii", errors="strict")
    lines = text.splitlines()
    if len(lines) != 8 or not lines[0].startswith("OPEN status=0 milliseconds=") or lines[-1] != "SUMMARY samples=5 failures=0":
        raise ValueError("incomplete primitive probe")
    opened = float(lines[0].split("=", 2)[2])
    if not math.isfinite(opened) or opened < 0:
        raise ValueError("invalid open time")
    rows = []
    for index, line in enumerate(lines[1:-1]):
        parts = line.split()
        if not parts or parts[0] != ("WARMUP" if index == 0 else "SAMPLE"):
            raise ValueError("unexpected primitive sample")
        fields = dict(part.split("=", 1) for part in parts[1:])
        if int(fields["index"]) != index or fields["status"] != "0" or fields["correct"] != "1":
            raise ValueError("failed or duplicated primitive sample")
        row = {name: float(fields[name]) for name in ("render_ms", "tokenize_ms", "generate_ms")}
        if any(not math.isfinite(value) or value < 0 for value in row.values()):
            raise ValueError("invalid primitive timing")
        row.update({name: int(fields[name]) for name in ("prompt_tokens", "output_bytes", "working_set", "peak_working_set")})
        if any(value <= 0 for name, value in row.items() if name in ("prompt_tokens", "output_bytes", "working_set", "peak_working_set")):
            raise ValueError("invalid primitive counts")
        rows.append(row)
    return {"open_ms": opened, "warmup": rows[0], "samples": rows[1:]}


def file_hash(path):
    digest = hashlib.sha256()
    with pathlib.Path(path).open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def prompt_for(task, fixture):
    parts = ["You are a precise coding assistant. Output only a unified git diff. "
             "Edit only the listed source files. Do not edit tests or build files.\n\n",
             "Editable files: ", ", ".join(task["sources"]), "\n\n", task["prompt"], "\n\n"]
    for path in sorted(fixture.iterdir()):
        if path.is_file() and path.suffix in (".c", ".h"):
            parts.extend(["File: ", path.name, "\n", path.read_text(encoding="utf-8"), "\n"])
    return ("<|im_start|>system\nYou are a precise coding assistant.<|im_end|>\n"
            "<|im_start|>user\n" + "".join(parts) + "<|im_end|>\n<|im_start|>assistant\n")


def command_ok(record):
    return record["outcome"] == "exited" and record["exit_code"] == 0


def save_json(path, data):
    temporary = path.with_suffix(path.suffix + ".tmp")
    temporary.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    os.replace(temporary, path)


def run_baseline(output, model, backend, runner, controls):
    protocol_bytes = PROTOCOL.read_bytes()
    protocol = json.loads(protocol_bytes)
    if file_hash(model) != protocol["model_sha256"] or file_hash(backend) != protocol["stock_executable_sha256"]:
        raise ValueError("model or stock executable does not match the fixed protocol")
    corpus_bytes = (HERE / "corpus.json").read_bytes()
    tasks = json.loads(corpus_bytes)["tasks"]
    control_rows = json.loads(pathlib.Path(controls).read_text(encoding="utf-8"))
    controls_ok = all(any(row.get("task") == task["id"] and row.get("revision") == task["revision"]
                          and row.get("baseline") == 1 and row.get("reference") == 0
                          for row in control_rows) for task in tasks)
    if not controls_ok:
        raise ValueError("control results do not match every pinned corpus fixture")
    output = pathlib.Path(output).resolve()
    output.mkdir(parents=True, exist_ok=False)
    recorder = TraceRecorder(output / "trace", {
        "protocol_sha256": hashlib.sha256(protocol_bytes).hexdigest(),
        "corpus_sha256": hashlib.sha256(corpus_bytes).hexdigest(),
        "fixture_revisions": {task["id"]: task["revision"] for task in tasks},
        "model_sha256": protocol["model_sha256"], "backend_commit": protocol["backend_commit"],
        "stock_executable_sha256": protocol["stock_executable_sha256"],
        "control_results_sha256": file_hash(controls), "limitations": protocol["limitations"],
    }, runner)
    # Avoid ambient backend options changing the declared experiment.
    for name in list(os.environ):
        if name.upper().startswith("LLAMA_ARG_"):
            del os.environ[name]
    base = [str(backend), "--offline", "-m", str(model), "--no-conversation", "--no-display-prompt",
            "--temp", str(protocol["temperature"]), "--seed", str(protocol["seed"]),
            "-n", str(protocol["generation_tokens"]), "-c", str(protocol["context_tokens"]),
            "-t", str(protocol["threads"]), "-tb", str(protocol["threads"]),
            "-b", str(protocol["batch_tokens"]), "-ub", str(protocol["batch_tokens"]),
            "-ngl", "all", "-fit", "off", "--log-verbosity", "0"]
    warm_prompt = "<|im_start|>user\nReturn the sum of 19 and 23.<|im_end|>\n<|im_start|>assistant\n"
    warmup = recorder.command("warmup", base + ["-p", warm_prompt], ROOT, "root", protocol["timeout_seconds"])
    if not command_ok(warmup):
        raise RuntimeError("warmup failed; see trace")
    attempts = []
    for task in tasks:
        for trial in range(protocol["trials_per_task"]):
            case = output / (task["id"] + "-" + str(trial + 1))
            case.mkdir()
            created = recorder.command(task["id"] + ":create", [sys.executable, str(HERE / "create_corpus.py"),
                                       "--output", str(case / "corpus")], ROOT, warmup["operation_id"], 120)
            result = {"task": task["id"], "trial": trial + 1, "revision": task["revision"],
                      "outcome": "fixture_failed", "wall_seconds": None}
            if command_ok(created):
                fixture = case / "corpus" / task["repository"]
                prompt = prompt_for(task, fixture)
                (case / "prompt.txt").write_text(prompt, encoding="utf-8", newline="\n")
                generated = recorder.command(task["id"] + ":generate", base + ["-p", prompt], ROOT,
                                             created["operation_id"], protocol["timeout_seconds"])
                result["wall_seconds"] = generated["wall_seconds"]
                result["generation_operation_id"] = generated["operation_id"]
                result["outcome"] = generated["outcome"] if not command_ok(generated) else "format_failed"
                data = (recorder.directory / generated["output_file"]).read_bytes()
                if command_ok(generated) and generated["output_truncated"]:
                    result["outcome"] = "censored_output_truncated"
                elif command_ok(generated) and b"[end of text]" not in data:
                    result["outcome"] = "censored_incomplete"
                patch = extract_patch(data, task["sources"]) if command_ok(generated) and not generated["output_truncated"] else None
                if patch:
                    patch_file = case / "candidate.diff"
                    patch_file.write_text(patch, encoding="utf-8", newline="\n")
                    check = recorder.command(task["id"] + ":patch_check", ["git", "-C", str(fixture), "apply", "--check", str(patch_file)], ROOT, generated["operation_id"], 30)
                    result["outcome"] = "patch_failed"
                    if command_ok(check):
                        applied = recorder.command(task["id"] + ":patch_apply", ["git", "-C", str(fixture), "apply", str(patch_file)], ROOT, check["operation_id"], 30)
                        if command_ok(applied):
                            build = case / "build"
                            configure = ["cmake", "-S", str(HERE / "oracles"), "-B", str(build), "-A", "x64", f"-DFIXTURE={fixture.as_posix()}", f"-DORACLE={(ROOT / task['oracle']).as_posix()}"]
                            configured = recorder.command(task["id"] + ":configure", configure, ROOT, applied["operation_id"], 120)
                            result["outcome"] = "build_failed"
                            if command_ok(configured):
                                built = recorder.command(task["id"] + ":build", ["cmake", "--build", str(build), "--config", "Debug"], ROOT, configured["operation_id"], 120)
                                if command_ok(built):
                                    oracle = recorder.command(task["id"] + ":oracle", [str(build / "Debug" / "corpus_oracle.exe")], ROOT, built["operation_id"], 30)
                                    result["outcome"] = "passed" if command_ok(oracle) else "oracle_failed"
            attempts.append(result)
            save_json(output / "attempts.json", attempts)
            print(f"{task['id']} trial {trial + 1}: {result['outcome']}", flush=True)
    summary = summarize(attempts, [task["id"] for task in tasks], protocol["trials_per_task"])
    summary["reference_controls_passed"] = controls_ok
    save_json(output / "summary.json", summary)
    return summary


def summarize(attempts, task_ids, trials):
    tasks = {}
    for task in task_ids:
        rows = [item for item in attempts if item["task"] == task]
        durations = [item["wall_seconds"] for item in rows if item.get("wall_seconds") is not None]
        tasks[task] = {"attempts": len(rows), "passed": sum(item["outcome"] == "passed" for item in rows),
                       "missing": max(0, trials - len(rows)), "wall_seconds": durations,
                       "median_wall_seconds": statistics.median(durations) if durations else None}
    return {"tasks": tasks, "minimum_useful": bool(tasks) and all(
        item["attempts"] == trials and item["passed"] >= 1 for item in tasks.values())}


def extract_patch(data, allowed):
    """Accept only complete text patches targeting declared fixture sources."""
    if not allowed or len(set(allowed)) != len(allowed):
        return None
    try:
        text = data.decode("utf-8", errors="strict").replace("\r\n", "\n").strip()
    except UnicodeDecodeError:
        return None
    marker = "[end of text]"
    if not text.endswith(marker):
        return None
    text = text[:-len(marker)].strip()
    if text.startswith("```diff\n") and text.endswith("```"):
        text = text[8:-3].strip()
    text += "\n"
    lines = text.splitlines()
    if not lines or not lines[0].startswith("diff --git "):
        return None
    sections = []
    for line in lines:
        if line.startswith("diff --git "):
            match = re.fullmatch(r"diff --git a/([A-Za-z0-9_.-]+) b/([A-Za-z0-9_.-]+)", line)
            if not match or match[1] != match[2] or match[1] not in allowed:
                return None
            sections.append([match[1], 0, 0, 0])
        elif not sections:
            return None
        elif line.startswith("--- "):
            if line != "--- a/" + sections[-1][0]:
                return None
            sections[-1][1] += 1
        elif line.startswith("+++ "):
            if line != "+++ b/" + sections[-1][0]:
                return None
            sections[-1][2] += 1
        elif line.startswith("@@ "):
            sections[-1][3] += 1
        elif not (line.startswith((" ", "+", "-", "index ", "\\ No newline at end of file")) or not line):
            return None
    if any(old != 1 or new != 1 or hunks == 0 for _, old, new, hunks in sections):
        return None
    return text


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--model", type=pathlib.Path, required=True)
    parser.add_argument("--backend", type=pathlib.Path, required=True)
    parser.add_argument("--runner", type=pathlib.Path, required=True)
    parser.add_argument("--controls", type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        summary = run_baseline(args.output, args.model.resolve(strict=True), args.backend.resolve(strict=True),
                               args.runner.resolve(strict=True), args.controls.resolve(strict=True))
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"stock baseline stopped: {exc}", file=sys.stderr)
        return 1
    print("minimum useful threshold:", "met" if summary["minimum_useful"] else "not met")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
