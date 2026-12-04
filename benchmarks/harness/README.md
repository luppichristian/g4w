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
python benchmarks/harness/validate_corpus.py --output 'out/corpus validation'
```

Creation refuses an existing output directory, verifies source and oracle
hashes before copying, and checks deterministic Git revisions. `git reset
--hard <pinned revision>` resets tracked bytes in a disposable fixture; remove
untracked files only within an explicitly owned disposable fixture. The tests
replay creation twice and check reset. The validation command builds the
authored baseline and known-good reference for each visible oracle; each
baseline must fail and each reference must pass. It runs only these authored
sources and is not a sandbox or a protected grading service.

The named `blind` family reserves a separate lineage, but its source and oracle
are visible in this repository. It is not a blind holdout. Fresh, inaccessible
tasks and protected grading are required before any blind or release claim;
T08 owns that separation. This small starter corpus cannot establish that
recursive planning improves outcomes or calibrate release thresholds. Do not
run untrusted candidate code with this validation script.
