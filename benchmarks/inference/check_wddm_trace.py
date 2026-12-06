"""Conservative, offline check for selected WDDM events in an Nsight SQLite export.

Presence does not identify the target process, prove completeness, measure
residency or establish that a transfer affected model weights.
"""

import argparse
import sqlite3
import sys
from contextlib import closing
from pathlib import Path

TASKS = (
    "DeviceAllocation",
    "AdapterAllocation",
    "VidMmProcessBudgetChange",
    "VidMmProcessUsageChange",
    "VidMmProcessCommitmentChange",
    "VidMmProcessDemotedCommitmentChange",
)
REQUIRED = {"ETW_EVENTS", "GENERIC_EVENT_TYPES", "StringIds"}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("sqlite_export", type=Path)
    args = parser.parse_args()
    if not args.sqlite_export.is_file():
        print("missing: SQLite export does not exist")
        return 2
    try:
        with closing(sqlite3.connect(args.sqlite_export.resolve().as_uri() + "?mode=ro", uri=True)) as db:
            tables = {row[0] for row in db.execute("SELECT name FROM sqlite_master WHERE type='table'")}
            missing = REQUIRED - tables
            if missing:
                print("missing: " + ", ".join(sorted(missing)))
                return 1
            placeholders = ",".join("?" for _ in TASKS)
            query = f"""
                SELECT task.value, COUNT(*) FROM ETW_EVENTS AS event
                JOIN GENERIC_EVENT_TYPES AS kind ON kind.typeId = event.typeId
                JOIN StringIds AS provider ON provider.id = kind.etwProviderNameId
                JOIN StringIds AS task ON task.id = kind.etwTaskNameId
                WHERE provider.value = ? AND task.value IN ({placeholders})
                GROUP BY task.value
            """
            counts = dict(db.execute(query, ("Microsoft-Windows-DxgKrnl", *TASKS)))
    except sqlite3.Error as error:
        print(f"invalid SQLite export: {error}", file=sys.stderr)
        return 2
    for task in TASKS:
        print(f"{task}={counts.get(task, 0)}")
    if not counts:
        print("missing: no selected WDDM events observed")
        return 1
    print("events present; unqualified: attribution and completeness are unverified")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
