"""Create disposable fixture repositories from checked-in, hashed snapshots."""

import argparse
import hashlib
import json
import os
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
TEMPLATES = ROOT / "tests" / "fixtures" / "corpus"
LOCK = pathlib.Path(__file__).with_name("corpus.json")


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def safe_component(value):
    if not value or value in {".", ".."} or pathlib.PurePath(value).name != value:
        raise ValueError(f"unsafe fixture path: {value!r}")
    return value


def snapshot_files(task):
    name = safe_component(task["repository"])
    template = TEMPLATES / name
    result = {}
    for path in sorted(template.iterdir()):
        if not path.is_file() or path.is_symlink():
            raise ValueError(f"unexpected template entry: {path}")
        result[path.name] = path.read_bytes()
    result["LICENSE"] = (TEMPLATES / "LICENSE").read_bytes()
    result["TASK.txt"] = (task["prompt"] + "\n").encode("utf-8")
    source_list = " ".join(safe_component(source) for source in task["sources"])
    result["CMakeLists.txt"] = (
        "cmake_minimum_required(VERSION 3.25)\n"
        "project(corpus_fixture LANGUAGES C)\n"
        "set(CMAKE_C_STANDARD 17)\n"
        f"add_library(fixture STATIC {source_list})\n"
        "target_include_directories(fixture PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})\n"
    ).encode("utf-8")
    return result


def file_manifest(files):
    return {name: sha256(data) for name, data in sorted(files.items())}


def snapshot_sha256(files):
    encoded = json.dumps(file_manifest(files), sort_keys=True, separators=(",", ":")).encode("utf-8")
    return sha256(encoded)


def initialize_repository(repository):
    environment = {key: value for key, value in os.environ.items() if not key.upper().startswith("GIT_")}
    environment.update({
        "GIT_CONFIG_NOSYSTEM": "1", "GIT_CONFIG_GLOBAL": os.devnull,
        "GIT_AUTHOR_NAME": "g4w fixture", "GIT_AUTHOR_EMAIL": "fixture@example.invalid",
        "GIT_COMMITTER_NAME": "g4w fixture", "GIT_COMMITTER_EMAIL": "fixture@example.invalid",
        "GIT_AUTHOR_DATE": "2000-01-01T00:00:00+00:00",
        "GIT_COMMITTER_DATE": "2000-01-01T00:00:00+00:00",
    })
    def run(*arguments):
        return subprocess.check_output(
            ["git", "-c", "core.autocrlf=false", "-c", "core.hooksPath=", *arguments],
            cwd=repository, env=environment, stderr=subprocess.PIPE,
        ).decode("ascii").strip()
    run("init", "--quiet")
    run("config", "--local", "core.autocrlf", "false")
    run("add", "--", ".")
    run("commit", "--quiet", "-m", "Fixture snapshot")
    return run("rev-parse", "HEAD")


def create(output):
    if output.exists():
        raise ValueError(f"output already exists: {output}")
    lock = json.loads(LOCK.read_text(encoding="utf-8"))
    snapshots = []
    for task in lock["tasks"]:
        files = snapshot_files(task)
        if snapshot_sha256(files) != task["snapshot_sha256"]:
            raise ValueError(f"fixture snapshot changed: {task['repository']}")
        oracle = pathlib.PurePosixPath(task["oracle"])
        if oracle.is_absolute() or ".." in oracle.parts:
            raise ValueError("unsafe oracle path")
        if sha256((ROOT / oracle).read_bytes()) != task["oracle_sha256"]:
            raise ValueError(f"oracle changed: {task['oracle']}")
        reference = pathlib.Path(__file__).with_name("reference") / oracle.name
        if sha256(reference.read_bytes()) != task["reference_sha256"]:
            raise ValueError(f"reference changed: {reference.name}")
        snapshots.append((task, files))
    output.mkdir(parents=True)
    for task, files in snapshots:
        repository = output / task["repository"]
        repository.mkdir()
        for name, data in files.items():
            (repository / safe_component(name)).write_bytes(data)
        revision = initialize_repository(repository)
        if revision != task["revision"]:
            raise ValueError(f"fixture Git revision mismatch: {task['repository']}")
    shutil.copyfile(LOCK, output / "manifest.json")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=pathlib.Path, required=True)
    args = parser.parse_args()
    try:
        create(args.output)
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError) as error:
        print(f"corpus creation failed: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
