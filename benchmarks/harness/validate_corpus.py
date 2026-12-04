"""Build authored fixtures only; this is not the protected T08 grader."""

import argparse
import json
import pathlib
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve().parent
ROOT = HERE.parents[1]


def command(arguments):
    result = subprocess.run(arguments, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if result.returncode:
        raise RuntimeError(f"command failed: {arguments}\n{result.stdout}")
    return result.stdout


def validate(output):
    if output.exists():
        raise ValueError(f"output already exists: {output}")
    output.mkdir(parents=True)
    corpus = output / "corpus"
    command([sys.executable, str(HERE / "create_corpus.py"), "--output", str(corpus)])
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
            command(configure)
            command(["cmake", "--build", str(build), "--config", "Debug"])
            result = subprocess.run([str(build / "Debug" / "corpus_oracle.exe")],
                                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            results[variant] = result.returncode
        if results != {"baseline": 1, "reference": 0}:
            raise RuntimeError(f"unexpected outcomes for {task['id']}: {results}")
        records.append({"task": task["id"], "revision": task["revision"], **results})
        print(f"{task['id']}: baseline rejected; reference passed", flush=True)
    (output / "results.json").write_text(json.dumps(records, indent=2) + "\n", encoding="utf-8")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        validate(args.output.resolve())
    except (OSError, RuntimeError, ValueError) as error:
        print(f"corpus validation failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
