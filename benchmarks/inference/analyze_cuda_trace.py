"""Summarize explicit CUDA copies in an Nsight Systems SQLite export.

The first recorded kernel is a reproducible timestamp, not proof that model
loading is complete. These counts do not account for WDDM migration or label
the tensors associated with individual copies.
"""
import argparse
import contextlib
import json
import pathlib
import sqlite3


def summarize(path):
    uri = pathlib.Path(path).resolve().as_uri() + "?mode=ro"
    with contextlib.closing(sqlite3.connect(uri, uri=True)) as db:
        invalid = db.execute(
            "SELECT COUNT(*) FROM CUPTI_ACTIVITY_KIND_MEMCPY "
            "WHERE start IS NULL OR start < 0 OR bytes IS NULL OR bytes < 0 "
            "OR copyKind IS NULL OR srcKind IS NULL OR dstKind IS NULL"
        ).fetchone()[0]
        invalid_kernels = db.execute(
            "SELECT COUNT(*) FROM CUPTI_ACTIVITY_KIND_KERNEL WHERE start IS NULL OR start < 0"
        ).fetchone()[0]
        if invalid or invalid_kernels:
            raise ValueError("trace has malformed timing or copy records")
        first_kernel = db.execute(
            "SELECT MIN(start) FROM CUPTI_ACTIVITY_KIND_KERNEL"
        ).fetchone()[0]
        if first_kernel is None:
            raise ValueError("trace has no recorded GPU kernels")
        kinds = dict(db.execute("SELECT id, label FROM ENUM_CUDA_MEMCPY_OPER"))
        memory_kinds = dict(db.execute("SELECT id, label FROM ENUM_CUDA_MEM_KIND"))
        result = {"first_kernel_ns": first_kernel, "copies": []}
        for kind, count, size, maximum in db.execute(
            "SELECT copyKind, COUNT(*), SUM(bytes), MAX(bytes) "
            "FROM CUPTI_ACTIVITY_KIND_MEMCPY WHERE start >= ? GROUP BY copyKind",
            (first_kernel,),
        ):
            if kind not in kinds or not kinds[kind] or size is None or maximum is None:
                raise ValueError("trace has an unknown or incomplete copy record")
            result["copies"].append({"kind": kinds[kind], "count": count,
                                     "bytes": size, "max_bytes": maximum})
        result["kernel_count"] = db.execute(
            "SELECT COUNT(*) FROM CUPTI_ACTIVITY_KIND_KERNEL"
        ).fetchone()[0]
        result["copy_paths"] = []
        for phase, condition in (("before_first_kernel", "start < ?"),
                                 ("after_first_kernel", "start >= ?")):
            query = ("SELECT copyKind, srcKind, dstKind, COUNT(*), SUM(bytes), MAX(bytes) "
                     "FROM CUPTI_ACTIVITY_KIND_MEMCPY WHERE " + condition +
                     " GROUP BY copyKind, srcKind, dstKind")
            for kind, src, dst, count, size, maximum in db.execute(query, (first_kernel,)):
                if not kinds.get(kind) or not memory_kinds.get(src) or not memory_kinds.get(dst):
                    raise ValueError("trace has an unknown copy or memory kind")
                result["copy_paths"].append({"phase": phase, "kind": kinds[kind],
                    "source": memory_kinds[src], "destination": memory_kinds[dst],
                    "count": count, "bytes": size, "max_bytes": maximum})
        return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sqlite", type=pathlib.Path, help="Nsight Systems SQLite export")
    args = parser.parse_args()
    try:
        print(json.dumps(summarize(args.sqlite), indent=2))
    except (OSError, sqlite3.Error, ValueError) as exc:
        parser.exit(1, f"trace analysis failed: {exc}\n")


if __name__ == "__main__":
    main()
