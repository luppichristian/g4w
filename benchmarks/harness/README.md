# P0 starter corpus

`corpus.json` pins three original MIT-licensed fixture repositories by their
Git commit, canonical file-hash snapshot, task family and lineage. The budget
case requires a joint capacity constraint that per-input checks miss. The
multi-file ledger case requires coordinated validation, account changes, fees,
duplicate handling and audit publication. The parser is a separate family.

Create disposable Git repositories in a new directory, without a network:

```powershell
python benchmarks/harness/create_corpus.py --output 'out/my corpus'
python benchmarks/harness/test_corpus.py
cmake --preset win-mock-debug
cmake --build --preset win-mock-debug
python benchmarks/harness/validate_corpus.py --runner 'out/pinned mock debug/Debug/g4w_trace_exec.exe' --output 'out/corpus validation'
```

Creation refuses an existing output directory, verifies source and oracle
hashes before copying, and checks deterministic Git revisions. `git reset
--hard <pinned revision>` resets tracked bytes in a disposable fixture; remove
untracked files only within an explicitly owned disposable fixture. The tests
replay creation twice and check reset. The validation command builds the
authored baseline and known-good reference for each visible oracle; each
baseline must fail and each reference must pass. It runs only these authored
sources and is not a sandbox or a protected grading service. It requires the
native runner built above and a Windows developer shell with the pinned tools.

Each validation run writes `results.json`, partial results and a `trace/`
directory. The trace contains the corpus revisions, runner hash, command lineage,
exit statuses, wall times and bounded output files. CPU time and peak memory are
not measured. Timed-out commands use the runner's owned-process cleanup; an
interrupted recorder can leave a started operation without a finished record.

The named `blind` family reserves a separate lineage, but its source and oracle
are visible in this repository. It is not a blind holdout. Fresh, inaccessible
tasks and an appropriate evaluation method are required before any blind or
release claim. This small starter corpus cannot establish that
recursive planning improves outcomes or calibrate release thresholds. Do not
run untrusted candidate code with this validation script.
