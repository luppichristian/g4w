"""Build authored fixtures only; this is not the protected T08 grader."""

import argparse
import json
import pathlib
import sys
import hashlib

from trace_run import TraceRecorder

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def command(recorder, label, arguments, parent, timeout=120):
    result = recorder.command(label, arguments, ROOT, parent, timeout)
    if result["outcome"] != "exited" or result["exit_code"] != 0:
        raise RuntimeError(f"{label} failed; see {result['output_file']}")
    return result


def validate(output, runner):
    if output.exists():
        raise ValueError(f"output already exists: {output}")
    output.mkdir(parents=True)
    corpus_source = (HERE / "corpus.json").read_bytes()
    tasks = json.loads(corpus_source)["tasks"]
    recorder = TraceRecorder(output / "trace", {
        "corpus_sha256": hashlib.sha256(corpus_source).hexdigest(),
        "fixture_revisions": {task["id"]: task["revision"] for task in tasks},
        "model": "none (authored fixture controls)", "backend": "none",
        "limitations": "host execution; outputs and visible oracles are not protected from executed code",
    }, runner)
    command(recorder, "cmake_version", ["cmake", "--version"], "root", 10)
    corpus = output / "corpus"
    creation = command(recorder, "create_corpus", [sys.executable, str(HERE / "create_corpus.py"), "--output", str(corpus)], "root")
    manifest = json.loads((corpus / "manifest.json").read_text(encoding="utf-8"))
    records = []
    for task in manifest["tasks"]:
        fixture = corpus / task["repository"]
        oracle = ROOT / task["oracle"]
        reference = HERE / "reference" / oracle.name
        results = {}
        for variant in ("baseline", "reference"):
            build = output / (task["id"] + "-" + variant)
            configure = ["cmake", "-S", str(HERE / "oracles"), "-B", str(build),
                         "-A", "x64", f"-DFIXTURE={fixture.as_posix()}", f"-DORACLE={oracle.as_posix()}"]
            if variant == "reference":
                configure.append(f"-DREFERENCE={reference.as_posix()}")
            configured = command(recorder, task["id"] + ":" + variant + ":configure", configure, creation["operation_id"])
            built = command(recorder, task["id"] + ":" + variant + ":build", ["cmake", "--build", str(build), "--config", "Debug"], configured["operation_id"])
            result = recorder.command(task["id"] + ":" + variant + ":oracle",
                                      [str(build / "Debug" / "corpus_oracle.exe")], ROOT, built["operation_id"], 30)
            results[variant] = result["exit_code"] if result["outcome"] == "exited" else result["outcome"]
            (output / "results.partial.json").write_text(json.dumps({"completed": records, "current_task": task["id"], "observed": results}, indent=2) + "\n", encoding="utf-8")
        if results != {"baseline": 1, "reference": 0}:
            raise RuntimeError(f"unexpected outcomes for {task['id']}: {results}")
        records.append({"task": task["id"], "revision": task["revision"], **results})
        print(f"{task['id']}: baseline rejected; reference passed", flush=True)
    (output / "results.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, required=True)
    parser.add_argument("--runner", type=pathlib.Path, required=True, help="built g4w_trace_exec.exe")
    args = parser.parse_args()
    try:
        validate(args.output.resolve(), args.runner)
    except (OSError, RuntimeError, ValueError) as error:
        print(f"corpus validation failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
