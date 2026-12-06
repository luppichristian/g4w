# g4w implementation backlog

[Release plan](PLAN.md) · [Normative specification](SPEC.md) · [Contributor instructions](AGENTS.md)

**Current direction:** Run g4w directly on the user's machine and edit the chosen project in place. Do not require an isolated workspace, a separate candidate copy, or an OS process sandbox. Commands run with the user's account access. The remaining entries name prerequisites, a test label, intended files and a result to demonstrate.

**Specification mismatch:** [SPEC.md](SPEC.md) still requires isolated candidates, confined execution and protected grading. Those requirements conflict with the user's direct-host direction and are not revised by this plan-and-backlog-only update. Reconcile SPEC and its §16 gates in a later authorized specification change; do not claim those old gates are met by host execution.

## How to use this file

- Pick an unchecked task whose **Needs** entries have passed. Independent tasks can proceed separately when owners and files do not conflict. Never use an unchecked prerequisite as proof of a working interface.
- Before editing, name the failure or observable behavior and write the smallest relevant test or reproduction. Implement the slice, run it, then check the nearest integration boundary. Give CTest cases the task ID and the named label. Evaluation and packaging tasks may use a recorded runner instead. See [AGENTS.md](AGENTS.md) for the command contract.
- Check a box only after its proof passes. Append a short evidence line under the task with the date, build or source identity, command, result and redacted log or manifest path. Record actual failures, blocked dependencies and next steps without checking the box. Reopen superseded evidence and its affected dependents.
- **One task, one local Git commit.** Commit each verified task separately, including its checkbox and evidence. Begin the subject with its ID, for example `T01 Bootstrap the native C17 build`. Never batch multiple tasks into a single commit. Follow [AGENTS.md](AGENTS.md#one-commit-per-task) for staging and handoff.
- **Runtime path** requires T01–T19 and T22–T68. T20–T21 and T69–T70 are separate research work. Start P2 early, alongside P3 when appropriate. A blocked experiment stays open. Record its disposition before T59. Major backend specialization requires the P2 experiment and a positive investment decision. Stock qualification and ordinary integration can proceed without trained weights.
- Gates accumulate. Completing a vertical slice does not certify release safety. Use the matrix below to find the required evidence. Track additional work by appending stable IDs rather than renumbering existing references.

## Specification coverage

| SPEC requirement | Implementation and proof |
|---|---|
| G4W-01, G4W-02, G4W-02A | T01–T03, T18, T44, T49, T68 |
| G4W-03, G4W-03A | T24–T27, T32, T52 |
| G4W-04, G4W-04A, G4W-04B | T12–T18, T24, T27, T50–T53 |
| G4W-05, G4W-05A | T15, T37–T39, T46 |
| G4W-06, G4W-06A | T04–T05, T55 |
| G4W-07, G4W-07A | T10–T11, T56–T58 |
| G4W-08, G4W-08A | T05, T55–T59 |
| G4W-09, G4W-09A, G4W-09B | T16–T17, T35–T36, T40–T42, T50–T52 |
| G4W-10, G4W-10A | T06, T08, T31, T33–T34, T41–T44, T47, T60 |
| G4W-11, G4W-11A, G4W-11B, G4W-11C, G4W-11D | T22–T25, T28–T30, T32, T61 |
| G4W-12, G4W-12A | T31, T45–T46 |
| G4W-13 | T47–T49, T62, T64 |
| G4W-14, G4W-14A | T19–T21, T55, T70 |
| G4W-15, G4W-15A | T07–T09, T18–T19, T53–T54, T59, T65, T69 |
| G4W-16, G4W-17 | T09, T18, T21, T32, T49, T54, T59–T70 |

## Release evidence index

The legacy [SPEC §16](SPEC.md#16-acceptance-and-implementation-gates) rows require reconciliation with the direct-host direction in T67. The task references below are an evidence index, not a claim that the old isolation gates still apply unchanged.

| Mandatory gate | Evidence tasks |
|---|---|
| Platform/model | T04, T05, T55, T63 |
| Atomic reasoning | T13, T14, T18, T50, T56 |
| Goal controller | T24, T26, T32, T52 |
| Concurrency | T10, T27, T29, T56, T58 |
| Inference correctness | T11, T57, T58, T59 |
| Virtual context | T15, T37, T38, T39 |
| Coding/verification | T35, T36, T40, T41, T42, T49, T65 |
| Security/integrations | T06, T08, T33, T34, T43, T44, T47, T60 |
| Capabilities | T38, T43, T44, T45 |
| Scoped memory | T28, T29, T30, T32 |
| Capability routing | T31, T45, T46 |
| Persistence/CLI | T22, T23, T25, T30, T47, T48, T61, T64 |
| Reliability/performance | T54, T59, T66 |
| Search integrity | T17, T24, T50, T52, T61 |
| Verification | T08, T41, T51, T52, T65 |

## P0 · Build, hardware and host execution

- [x] **T01 · Bootstrap the native build**\
  Needs none · `core` · `CMakeLists.txt`, `CMakePresets.json`, `src/`, `include/g4w/`\
  Create the three static targets and g4w executable with C17, x64, strict warnings for owned code and mock Debug/Release presets. Build from a clean path with spaces. Link a smoke CLI against both libraries and run a nonempty CTest suite.
  Evidence — 2026-12-04 · MSVC 19.42.34435, Windows SDK 10.0.22621, CMake 3.31.4 · configure/build/ctest `win-mock-debug` and `win-mock-release` · both built in new `out/mock debug` and `out/mock release` paths; 1/1 smoke test passed per preset (T01, core). Initial smoke failed with missing executable before implementation; toolchain pinning belongs to T02.

- [x] **T02 · Make builds reproducible**\
  Needs T01 · `core` · `cmake/`, `third_party/`, CI configuration\
  Pin toolchains, dependency sources, hashes, license metadata and offline cache behavior. Add matching CUDA presets alongside the mock presets, dependency integrity checks and Windows CI. Corrupt an archive and verify rejection. Rebuild offline after explicit population.
  Evidence — 2026-12-04 · MSVC 19.42.34435 / SDK 10.0.22621 / CMake 3.31.4 / CUDA 13.3.33 · mock Debug and Release with cached SQLite: 5/5 tests each; CUDA Debug and Release bootstrap: 4/4 each. Modified SQLite archive and extracted header were rejected; a subsequent clean extraction built and passed.
  Evidence — 2026-12-04 · explicit cache population followed by a preconfigured NMake Debug build in a disposable AppContainer with zero token capabilities and embedded debug symbols · 5/5 tests passed; the host loopback control connected while the isolated connection timed out. Log: `out/T02 isolated pinned/isolated.log`. This offline proof used a different generator and debug format from the standard VS presets.
  Limitations — Visual Studio discovery failed inside AppContainer; Ninja could not create a named pipe; NMake with program-database debug information timed out. Its CMake source verifier also exited `0xc0000005` intermittently under AppContainer (reproduced in `out/T02 isolated final/nmake-repeat.log`); 20 direct verifier runs passed. The cause remains unknown. Hosted CI has not run, and CUDA presets only detect the toolkit. These historical probes do not qualify the direct-host tool runner or inference.

- [x] **T03 · Define shared primitives**\
  Needs T01 · `core` · `src/core/`, `include/g4w/`\
  Implement checked arithmetic, bounded spans, errors, immutable buffers, generation-tagged handles, monotonic clocks and cancellable queues. Test overflow, allocation failure, stale IDs, recycling and shutdown with producers blocked.
  Evidence — 2026-12-04 · MSVC 19.42.34435 / Windows SDK 10.0.22621 · mock Debug and Release, CTest T03 core suite; compiler `/analyze` and `/fsanitize=address` focused executables · checked arithmetic, allocation failure, stale handle reuse, cancellation and blocked-producer shutdown passed. Logs and binaries under ignored `out/`.

- [x] **T04 · Load one stock model**\
  Needs T02, T03 · `gpu` · `src/inference/backend/`, `benchmarks/inference/`\
  Pin llama.cpp and a provisional GGUF manifest. Verify model, template, tokenizer and hashes before load. Compare token IDs, rendered boundaries and reference outputs. Reject mismatches and record exact build and device information.
  Evidence — 2026-12-05 · llama.cpp `8b8de44`, Qwen2.5-Coder-7B Q4_K_M SHA-256 `509287f78cb4d4cf6b3843734733b914b2c158e43e22a7f4bf5e963800894d3c` · MSVC 19.42.34435, SDK 10.0.22621, CUDA 13.3.33, RTX 4070 SUPER 12 GB, driver 610.88 · CUDA Release T04 5/5, mock Debug and Release 8/8 each; stock and adapter matched the plain reference output. Manifests and reproduction: `benchmarks/inference/`; logs: `out/T04 final build.log` and `out/T04 inputs/`.
  Limitations — The stock tokenizer misclassifies ordinary `</s>` and the GGUF tool template differs from the publisher reference. The adapter rejects the stock tokenizer, uses two tracked compatibility patches and the verified publisher template, and supports only trusted plain fixtures. The initial first-patch-only declared-EOS test failed; the follow-up regression passes. The model remains experimental: tool prompts, other model families and full-device placement are unqualified. The upstream Visual Studio unity build reports MSB8027; its two matching source names have separate compilation paths.

- [x] **T05 · Audit device placement and capacity**\
  Needs T04 · `gpu` · `benchmarks/inference/`, `src/inference/backend/`\
  Inspect every tensor including embeddings and output, transfers, WDDM budgets, effective slots and KV layouts. Run a long request among short ones. Label stock exceptions and test native overrides. Keep failed pairings out of release manifests.
  Finish by recording the exact model and backend, measured placement and transfers, observed budgets and effective capacity, mixed-request results, and what remains unknown under pressure. Repeat the relevant Debug and Release checks on the target GPU; do not infer physical residency from a device allocation.
  Evidence — 2026-12-06 · pinned llama.cpp `8b8de44`, Qwen2.5-Coder-7B Q4_K_M, RTX 4070 SUPER 12 GB · rebuilt the audit and CTest T05 passed 1/1 in CUDA Debug and 1/1 in CUDA Release; both trace-analysis fixture suites passed 2/2. The default puts the embedding on CPU; the tested override reports all 339 weight tensors in CUDA buffers. Bounded partitioned and unified KV tests reached their configured limits, and one mixed stock run processed a 1,926-token prompt alongside 550- and 568-token prompts. Earlier captured CUDA and WDDM traces and exact figures are recorded below. This completes the audit, not model/backend release qualification: maximum usable capacity, pressure, physical residency, transfer attribution and long-generation quality remain unverified. Configure emitted upstream Git-version warnings and the known MSB8027 warning.
  Progress — 2026-12-05 · pinned T04 backend and RTX 4070 SUPER · stock verbose load reported 29/29 layers yet placed `token_embd.weight` in a 292.36 MiB CPU-mapped buffer. The T05 CTest diagnostic compares the verified GGUF tensor table against the pinned backend's internal tensor map: 339 tensors, one host tensor by default and none with `token_embd.weight=CUDA0`; output weight reported CUDA0. Logs: `out/T05*`. This is not a WDDM residency proof. Effective capacity under pressure remains unverified.
  Progress — 2026-12-05 · unmodified upstream `llama-parallel`, native embedding override, three active clients, six requests, 16,384 total context · one batch contained 1,926-, 550- and 568-token prompts; all six completed at the 16-token cap. The CUDA KV allocation was 896 MiB for four 4,096-cell sequences using F16 keys and values. This is one exploratory run with unqualified stock tokenization, not a scheduler, quality or throughput qualification. Log: `out/T05 parallel long mixed.log`.
  Progress — 2026-12-05 · same-process DXGI local-memory snapshots during verified-model override audit: budget 11,774,459,904 bytes before and after load; process usage 0 before and 4,846,518,272 bytes after. Snapshot: `out/T05 audited override.tsv`. Continuous budget changes, eviction and migration were not measured.
  Progress — 2026-12-05 · Nsight Systems 2026.1.3, unmodified stock completion with CUDA embedding override and an eight-token cap · the first profiler invocation stalled and was stopped; a subsequent eight-second bounded capture produced `out/T05 bounded trace.nsys-rep` and SQLite export. Of 4,677,134,508 recorded host-to-device bytes, 4,320 bytes in 48 copies occurred after the first recorded GPU kernel (largest such copy 512 bytes); nine device-to-host copies totaled 5,474,304 bytes. This single short capture does not prove complete transfer behavior or physical residency under load, and the bounded profiler may terminate the target.
  Progress — 2026-12-05 · bounded Nsight Systems capture of the mixed stock run with embedding override, `out/T05 mixed trace.nsys-rep` and SQLite export · after the first recorded GPU kernel, 318 host-to-device copies totaled 29,859,736 bytes, 39 device-to-host copies totaled 62,650,368 bytes and 504 device-to-device copies totaled 2,113,929,216 bytes. There were 20,874 recorded kernels. The trace does not identify every tensor or establish WDDM physical residency; the bounded profiler may terminate the target.
  Progress — 2026-12-05 · analysis of the mixed SQLite trace and `out/T05 audited override.tsv`: 339 pageable host-to-device copies totaling 4,677,120,000 bytes finished before the first recorded kernel, exactly matching the count and total bytes of the enumerated tensors. This correlation suggests initial weight uploads but does not map copies to individual tensors; later pinned-memory transfers remain unattributed.
  Progress — 2026-12-05 · `win-cuda-debug` built the pinned diagnostic and passed its T05 hardware test 1/1 against the verified model. Upstream compilation emitted C4244 and C4068 warnings and the previously recorded MSB8027; build log: `out/T05 cuda debug build.log`. The corresponding Release T05 test also passed; neither run resolves the WDDM tracing blocker.
  Progress — 2026-12-05 · `py -3 tests/integration/test_cuda_trace_analysis.py` passed two synthetic SQLite checks; `py -3 benchmarks/inference/analyze_cuda_trace.py "out/T05 mixed trace.sqlite"` reproduced the mixed-copy totals. The initial test exposed an unclosed SQLite handle on Windows; explicit connection cleanup fixed it.
  Progress — 2026-12-06 · queried the pinned backend after creating empty contexts for 1,001 requested tokens and three sequences. Partitioned KV reported 1,536 total and 512 per sequence with an 84 MiB CUDA KV buffer; unified KV reported 1,024 total and 1,024 per sequence with a 56 MiB buffer. The partitioned backend log describes rounding down, although the reported total exceeds the request. Release T05 hardware test passed 1/1 after its new assertion first failed against the prior diagnostic. Logs: `out/T05 capacity red.log`, `out/T05 capacity test.log`, `out/T05 capacity audit.tsv`, `out/T05 capacity backend.log`. These empty-context measurements do not establish occupied KV, usable maximum, simultaneous admission or behavior under pressure.
  Progress — 2026-12-06 · `win-cuda-debug` rebuilt the extended audit and passed the same T05 hardware test 1/1; logs: `out/T05 capacity debug build.log`, `out/T05 capacity debug test.log`.
  Progress — 2026-12-06 · the hardware audit processed three independent sequences of one, two and three tokens in each KV layout, queried their contiguous position ranges, removed the second sequence and observed ranges of one, zero and three tokens. Release T05 passed 1/1 after the added assertion first failed against the earlier audit; logs: `out/T05 KV state red.log`, `out/T05 KV state test.log`. This checks logical sequence state and sibling preservation for a tiny fixture, not physical KV occupancy, long-request completion, pressure or maximum admission.
  Progress — 2026-12-06 · the same sequence-state audit passed the Debug T05 hardware test 1/1; logs: `out/T05 KV state debug build.log`, `out/T05 KV state debug test.log`.
  Progress — 2026-12-06 · filled the bounded test contexts with repeated synthetic token IDs. Partitioned KV held 512 tokens in sequence zero while its sibling retained three; unified KV held 1,021 in sequence zero plus three in its sibling. Both returned the backend's no-slot code 1 for an additional token, preserved the existing position ranges, and accepted a token after releasing space. Release and Debug T05 hardware tests passed 1/1 each after the new assertion first failed against the earlier audit. Evidence: `out/T05 KV limit red.log`, `out/T05 KV limit test.log`, `out/T05 KV limit debug test.log`, `out/T05 KV limit audit.tsv`. This does not measure a hardware maximum, WDDM pressure, model quality, generated long requests, eviction or replay.
  Progress — 2026-12-06 · an explicit-removal control replayed a fixed 129-token synthetic history in each KV layout and compared all 152,064 final logits with a 0.001 absolute tolerance. The separately captured Release run observed maximum error zero for both layouts and retained the untouched sibling where present. Release and Debug T05 hardware tests passed 1/1 each after the new assertion first failed against the earlier audit. Evidence: `out/T05 KV replay red.log`, `out/T05 KV replay test.log`, `out/T05 KV replay debug test.log`, `out/T05 KV replay audit.tsv`. This is not a long generation, scheduler recovery or an operating-system eviction test.
  Progress — 2026-12-06 · after that history, each layout greedily selected and evaluated 16 model tokens. The audit removed the sequence, replayed the prompt and the first eight evaluated tokens, then reproduced the remaining eight selections. Release and Debug T05 hardware tests passed 1/1 each after the new assertion first failed against the prior audit. Evidence: `out/T05 generated replay red.log`, `out/T05 generated replay test.log`, `out/T05 generated replay debug test.log`. This fixed-length control does not apply end-of-generation stopping, evaluate output quality or exercise a scheduler or WDDM eviction.
  Progress — 2026-12-06 · `out/t05-prepare-wddm-trace.ps1` verified the local model SHA-256 against its manifest and recorded the Nsight version, profiler and audit hashes, and a proposed CUDA/WDDM capture argument array in `out/T05-wddm-proposed-7abb3adb9f38468a81356a7bddb174a4/proposal.json`. The installed profiler's help lists all proposed options. The script starts no profiler and requests no elevation. WDDM memory tracing is system scope and the proposal is not collection evidence; its options, output, privilege boundaries and disabled-event warnings still require review before use.
  Progress — 2026-12-06 · the earlier proposal was superseded because launching the audit as a child of an elevated profiler would give it the profiler's privilege level. Revised proposal: `out/T05-wddm-proposed-6edb2d762b28493bac6ee239424945fa/proposal.json` separates a timed, system-wide WDDM-only profiler from the ordinary-user workload; CUDA tracing would need separate correlation. An unelevated no-target control disabled WDDM and exited 1 because no system-wide collection remained (`out/T05 independent wddm control.log`). The revised privileged collection and timing are unverified and require explicit authorization; neither proposal is residency evidence.
  Progress — 2026-12-06 · added DXGI process budget/usage snapshots at full-cache and replay checkpoints. In one Release run the reported budget stayed at 11,774,459,904 bytes; process usage was 5,018,484,736 bytes at the partitioned full/replay checkpoints and 4,989,124,608 at the unified full/replay checkpoints (`out/T05 WDDM workload audit.tsv`). Release and Debug T05 hardware tests passed 1/1 after the added assertion first failed against the earlier audit (`out/T05 WDDM workload red.log`, `out/T05 WDDM workload test.log`, `out/T05 WDDM workload debug test.log`). These snapshots show no pressured run or physical residency, migration or eviction. Rebuilding the audit invalidated the prior proposed trace hash; refreshed unrun proposal: `out/T05-wddm-proposed-e0bac75b0fa745289672568ff51008f9/proposal.json`.
  Progress — 2026-12-06 · discovered an installed NVIDIA `gpu_vram_usage_trace` recipe that may analyze WDDM memory events, but invoking its `--help` unexpectedly started an automatic dependency installer. It downloaded pip metadata and a wheel and began upgrading Nsight's private environment from pip 25.0.1 to 26.3 before being interrupted. Offline restoration from Nsight's bundled pip 25.0.1 wheel succeeded and `python -m pip --version` confirmed 25.0.1. Logs: `out/T05 recipe dependency installer.log`, `out/T05 recipe pip restore.log`. Downloaded cache artifacts may remain; no real WDDM analysis was run, and the recipe must not be invoked again without controlling its dependency installation.
  Progress — 2026-12-06 · inspected the installed recipe source read-only and added an offline SQLite checker for selected actual DxgKrnl allocation and budget/usage events. Two synthetic controls passed, including rejection of event-type metadata and unrelated providers without matching events (`out/T05 WDDM checker test.log`). The previous no-admin report exported successfully to SQLite but was correctly rejected because `ETW_EVENTS` and `GENERIC_EVENT_TYPES` were absent (`out/T05 disabled wddm export.log`, `out/T05 WDDM checker disabled-control.log`). Initial test execution also exposed an unclosed SQLite fixture handle on Windows, which was fixed. A positive checker result remains unqualified and does not attribute events to this process or prove residency, completeness or transfer behavior.
  Progress — 2026-12-06 · prepared separate local scripts for a timed system-wide WDDM-only collector (`out/t05-capture-wddm-only.ps1`) and an ordinary-user audit (`out/t05-run-normal-workload.ps1`). The collector correctly refused an unelevated invocation (`out/T05 elevated-only refusal.log`); an elevated capture has not been run. The ordinary-user control recorded PID, UTC times, input hashes and exit zero (`out/T05-wddm-workload-6fa4df77523045699d1e6f21ab057493/workload.json`). Its first invocation did not retain the Windows PowerShell process exit code and failed closed (`out/T05 normal workload control.log`); retaining the process handle fixed the second invocation. A capture would still need verified collection timing, matching process attribution, event completeness and local review; system-wide traces may contain other processes' GPU events.
  Progress — 2026-12-06 · after explicit user authorization to install prerequisites, collected an elevated WDDM-only system trace while the separately launched ordinary-user audit ran as PID 2736 (`out/T05-wddm-capture-bc75713dc8594ae08f5186c5498d5ffb/`, `out/T05-wddm-workload-3ce9c955632a4a8a81c94baf155e4c2f/`). Capture began at 11:43:49 UTC; workload ran 11:44:02–11:44:10 UTC and exited zero. Selected DxgKrnl events identified by payload PID include 250 adapter and 250 device allocation records, 124 usage changes and 364 commitment changes. Target local usage peaked at 5,016,387,584 bytes; target local commitment peaked at 5,019,783,168 bytes. No target budget-change or demoted-commitment events were observed; 125 unique target adapter handles matched no entries in the profiler's memory-transfer table (`out/T05 elevated WDDM target summary.log`). Those counts do not prove transfer absence, pressure behavior or continuous physical residency, and allocation handles have not been attributed to individual tensors. The trace is system-wide and may contain unrelated process activity.
  Historical blocker — 2026-12-05 · the process was not elevated. An Nsight Systems WDDM memory-trace control exited zero but warned that WDDM and memory events were disabled because administrative privileges were required (`out/T05 wddm control.log`). Its generated report is not WDDM evidence. A subsequent elevated collection is recorded above; migration/eviction and pressure behavior remain unverified.

- [x] **T06 · Run and supervise host tools**\
  Needs T02, T03 · `tools` · `src/harness/tools/`, `tests/integration/`\
  Launch local commands directly under the user's account with a selected working directory. Capture output and exit status; handle launch failure, timeout and cancellation, and clean up owned child processes. Build and test a small CMake fixture on the host. Report that commands have the account's normal filesystem, network and environment access; do not claim confinement.
  Verify a successful command and build/test, a nonzero exit, a missing executable, timeout and cancellation. Check that the selected directory is used and that owned processes are cleaned up. Use the existing mock Debug and Release presets for integration; keep fixtures and logs under `out/`.
  Evidence — 2026-12-06 · MSVC 19.42.34435 / Windows SDK 10.0.22621 / CMake 3.31.4 · mock Debug and Release CTest passed 9/9 each, including T06 host process and an actual CMake configure/build/CTest fixture. The focused test covers stdout/stderr, working directory, nonzero exit, missing executable, timeout, cancellation, descendant cleanup and bounded output; `/analyze /W4 /WX` and focused AddressSanitizer passed. The first build exposed a Win32 `DWORD` pointer type mismatch; a working-directory assertion initially failed on slash spelling; static analysis found excessive test stack use; an initial ASan link collided on object names. These were corrected before the passing runs. Commands run with the user's account access; process jobs provide lifetime management, not confinement.

- [x] **T07 · Define the evaluation corpus**\
  Needs T01 · `eval` · `benchmarks/harness/`, `tests/fixtures/`\
  Pin licensed small and multi-file repositories, task and lineage splits, expected failures, independent oracles and reset hashes. Include a harmful split and a task needing deep planning. Replay fixture creation twice and compare manifests.
  Evidence — 2026-12-04 · corpus v1, pinned Git revisions and SHA-256 manifest · `python benchmarks/harness/test_corpus.py` passed two creation/reset checks; `python benchmarks/harness/validate_corpus.py --output "out/T07 validation 4"` rejected all three baselines and passed all three reference controls. The reserved blind-family fixture and its oracle are public, not a blind release holdout; see `benchmarks/harness/README.md`.

- [x] **T08 · Build evaluation and traces**\
  Needs T03, T06, T07 · `eval` · `benchmarks/harness/`, `tests/integration/`\
  Run evaluation fixtures and independent checks directly on the host. Record versions, operation lineage, environment, resource use and outcomes. Demonstrate a failing control and a known-good control. Keep holdout material separate where practical and clearly label that host execution does not protect it from executed code.
  Verify that the recorded command and exit status distinguish both controls, and that each run identifies the fixture revision and model/backend configuration. Keep incomplete or failed runs in the record.
  Evidence — 2026-12-06 · pinned MSVC/CMake, Python 3.13 · host-runner corpus validation rejected all three baselines and passed all three reference controls; `out/T08-trace-eval-final-e103/` contains 20 started and 20 finished operation records, three expected nonzero exits, fixture revisions, runner hash and explicitly model-free configuration. Debug and Release mock CTest passed 10/10 each; T08 tests covered success, nonzero exit, timeout, missing executable, lineage, output and descendant cleanup. Native bridge passed `/analyze /W4 /WX`. The first trace test failed before implementation; the bridge integration test failed before its interface was added. CPU time and peak memory are not measured; host-run output and visible oracles are not protected from executed code.

- [x] **T09 · Freeze the stock baseline**\
  Needs T05, T08 · `eval` · `benchmarks/inference/`, `benchmarks/harness/`\
  Use a fixture-only stock runner to measure direct execution and cold/warm primitives on target hardware. Freeze baseline distributions, minimum useful thresholds, comparison regimes and censoring rules before tuning. Record an explicit P0 decision, including placement exceptions and the direct-host execution model.
  Record the exact inputs, model and backend, warm-up, repeated measurements, failures and environment with the baseline. Set thresholds from the measured results and declared workload needs, not from an unverified speed claim.
  Evidence — 2026-12-06 · RTX 4070 SUPER, Windows 11 build 26300 · [frozen protocol and baseline](benchmarks/harness/p0_stock_baseline.json) · all 3 reference controls passed; 0/9 direct attempts passed (6 patches failed apply checks, 3 completions were incomplete under the 512-token cap). The minimum of at least one success per task family was not met. Three fresh primitive processes passed, with 15 warm-model/fresh-context generation samples (median 202.108 ms); this is not a GPU residency or release-quality result. Raw traces: `out/T09-stock-baseline-v2-c215/` and `out/T09-primitive-baseline-59c4/`.
  Decision — no-go for this direct configuration's minimum; revise generation or workflow and measure again before qualification. The default stock input embedding is on CPU; WDDM transfer and physical residency under pressure remain unknown. Commands and generated fixture code run as the current user, without confinement. Existing SPEC §16 isolation requirements remain in conflict with the user's direct-host direction.
  Limitations — the first protocol's prompt failed to identify allowed edit files, so its 9 attempts are retained as invalid in `benchmarks/harness/p0_stock_baseline_v1_invalid.json` and `out/T09-stock-baseline-7d43/`. Trials within each task use the same deterministic configuration and visible fixtures; they are not independent or blind. The first GPU probe test failed due to a test output-pattern error; after correction the GPU Release test passed. Mock Debug and Release CTest passed 11/11 each. Process open measurements do not clear OS cache, and reported working set is host memory.

## P1 · Recursive proof on fixtures

- [ ] **T10 · Specify asynchronous request ownership**\
  Needs T03 · `core` · `include/g4w/`, `src/inference/`, `tests/unit/`\
  Implement a deterministic fake executor with per-item bulk acceptance, retained buffers, generational IDs, terminal reservations and cancellation. Saturate output, race shutdown and cancellation, and prove exactly one terminal event per accepted item in process.

- [ ] **T11 · Implement the four inference operations**\
  Needs T04, T10 · `gpu` · `src/inference/`, `tests/integration/`\
  Connect the stock native adapter to decide, score, extract and generate. Validate boundary tokens, normalized scores, grammar completion, stop handling, limits and request-local RNG. Compare with full reference logits, including ties and multi-token options.

- [ ] **T12 · Define typed graph inputs**\
  Needs T03, T07 · `graph` · `src/harness/graph/`, `tests/unit/`\
  Define goal, criterion, task, attempt, artifact, edge and reduction contracts with a temporary store. Validate untrusted proposals and criterion coverage. Reject malformed expansions, inaccessible evidence, stale nodes and cycles without partial insertion.

- [ ] **T13 · Execute a lazy AND/OR graph**\
  Needs T10, T12 · `graph` · `src/harness/graph/`, `tests/integration/`\
  Implement iterative expansion, ready counts, required children, OR eligibility, waiting parents and bounded fan-in. With eight live slots run a 10,000-level deterministic chain and a wide lazy fan-out. Check no lost obligations or native stack growth.

- [ ] **T14 · Decompose planning itself**\
  Needs T11, T13, T15 · `graph` · `src/harness/graph/`, `profiles/`, `tests/fixtures/`\
  Use the same model for local questions, invariant discovery, rival partitions and independent coverage review. Implement bounded action selection, tool proposals and typed expansion validation. Exercise an incomplete first plan, repeated planner question and joint-context escalation. Trace every requirement to checks without one global plan call.

- [ ] **T15 · Assemble fresh fixture contexts**\
  Needs T07, T12 · `context` · `src/harness/context/`, `tests/fixtures/`\
  Expose exact input ranges, a scoped fact store and token-budgeted prompts. Preserve mandatory evidence, trim optional context and reject impossible requests. Rebuild a child prompt without its parent transcript and compare evidence identity.

- [ ] **T16 · Run competing fixture patches**\
  Needs T06, T08, T15 · `work` · `src/harness/workspace/`, `src/harness/verify/`\
  Use dedicated fixtures to compare bounded edits and alternative patches directly on the host. Preserve the alternatives as diffs, run baseline and changed tests, and detect a locally successful patch that fails integrated checks.

- [ ] **T17 · Exercise provisional selection and reversal**\
  Needs T13, T16 · `graph` · `src/harness/graph/`, `src/harness/verify/`\
  Integrate one eligible attempt while siblings run. Refute it with a new development test, reopen a score-pruned alternative, repair one obligation and retain valid siblings. Assert no stale winner or dropped mandatory child.

- [ ] **T18 · Demonstrate real recursive work**\
  Needs T09, T14, T17 · `eval` · `benchmarks/harness/`, `tests/integration/`\
  Run A and B plus direct, few-large-agent, fixed-split and failure-triggered controls. Use actual model decisions and a multi-file fixture. Replay a failed plan and recovery. Record integrated outcome, phase costs, failure classes and a P1 decision even if quality falls.

## P2 · Protocol and early policy experiments

- [ ] **T19 · Stabilize the operation protocol**\
  Needs T18 · `eval` · `include/g4w/`, `benchmarks/harness/`, `training/`\
  Version actions, evidence, reductions, verifier labels, template and trace conversion. Run oracle-assisted planner, retrieval, leaf and integration diagnostics. Reject future evidence or hidden labels in prompts. Freeze P2 inputs and the first post-baseline split.

- [ ] **T20 · Compare models and training controls**\
  Needs T19 · `research` · `training/`, `benchmarks/harness/`\
  Measure feasible model sizes and quantizations. Use licensed data and matched prompt-only, coding-only and decomposition SFT controls. Include direct wins, deep wins and failed plans. Check split leakage, opt-in and memory before scaling. Record manifests and negative results.

- [ ] **T21 · Qualify or reject a trained artifact**\
  Needs T20 · `research` · `training/`, `benchmarks/inference/`\
  Export, quantize and retest through the Windows adapter. Compare integrated holdout quality, protocol validity, tool safety, memory and speed. Exercise fallback to the original manifest. Record the P2 decision and diagnose regressions before any major backend specialization.

## P3 · Durable controller and scoped memory

- [ ] **T22 · Create the durable store**\
  Needs T12, T19 · `store` · `src/harness/store/`, `tests/integration/`\
  Implement schema versions, workspace identity, serialized transactions, indexes, bounded readers and migrations. Run the P1 store contract suite against SQLite. Interrupt migration and prove recovery from a verified backup without losing a goal.

- [ ] **T23 · Publish immutable artifacts**\
  Needs T22 · `store` · `src/harness/store/`, `tests/integration/`\
  Stream, hash, flush, publish and then commit references. Interrupt each boundary and run concurrent readers with collection. Detect missing or corrupt payloads, quarantine affected claims and reclaim only unreferenced files.

- [ ] **T24 · Checkpoint recursive execution**\
  Needs T17, T23 · `store` · `src/harness/store/`, `src/harness/graph/`\
  Persist attempts, consumers, cursors, pruning proofs, comparison and incumbent atomically where coupled. Crash during expansion, selection and refutation. Restore the eligible frontier and rerun T17 across restart, including an invalidated bound.

- [ ] **T25 · Journal effects and usage**\
  Needs T22 · `store` · `src/harness/store/`, `src/harness/tools/`\
  Persist grants, intent, outcomes, checked counters and reservations before dependent work. Inject a disconnect after a non-idempotent operation. Require reconciliation, prevent double charging and preserve unknown usage conservatively across restarts.

- [ ] **T26 · Implement lifecycle and stopping**\
  Needs T24, T25 · `graph` · `src/harness/graph/`, `tests/unit/`\
  Implement all goal outcomes, open opportunities, effort, atomicity and watchdogs. Test medium, max with ultra, repeated failures, optional unavailability, mandatory blockers, explicit limits and policy changes. Verify max can continue after success and can stop with documented evidence.

- [ ] **T27 · Bound and fairly schedule the frontier**\
  Needs T24, T25 · `graph` · `src/harness/graph/`, `tests/stress/`\
  Implement lazy enumeration, incremental priority, descendant and completion reserves, backpressure and root fairness. Exercise deep and wide graphs with several active goals, a slow consumer and cancellation. Assert progress, bounded memory and no orphaned work.

- [ ] **T28 · Scope shared memory**\
  Needs T22, T23 · `store` · `src/harness/store/`, `tests/security/`\
  Implement typed queries, provenance, contradictions, revision status, explicit promotions and authorized transcript pagination. Test identical paths under different trust identities, speculative branches and cross-goal disclosure denial. Return unknown for incomplete absence queries.

- [ ] **T29 · Coalesce compatible investigations**\
  Needs T25, T27, T28 · `graph` · `src/harness/graph/`, `tests/integration/`\
  Check canonical identity after hashes, subscriptions, cycle detection, funding and retry ownership. Cancel a producer or last consumer. Preserve independent samples and effectful calls. Keep cross-goal sharing off by default and reject unsupported opt-ins.

- [ ] **T30 · Control retention and recovery**\
  Needs T23, T25, T28 · `store` · `src/harness/store/`, `tests/stress/`\
  Bound WAL readers, compact history, paginate evidence and implement inspection, export and deletion across derived caches. Simulate quota exhaustion and a slow reader. Preserve required evidence or block explicitly. Verify deletion consequences and backup exclusions.

- [ ] **T31 · Implement configuration and grants**\
  Needs T19, T25 · `core` · `src/harness/config/`, `src/harness/tools/`\
  Parse schema 3, migrate schema 2 logical caps, resolve defaults and validate CLI overrides. Pin manifests and trust roots. Reject ambiguous paths, incompatible fields, inherited permission escalation and untrusted project overrides. Test revocation on queued work.

- [ ] **T32 · Pass durable-controller integration**\
  Needs T26, T27, T29, T30, T31 · `store` · `tests/integration/`, `tests/stress/`\
  Run multi-goal mixed search through pause, forced termination, changed workspace, revoked permission and resume. Check replay safety, counters, stale evidence and independent best results. Save P3 recovery traces and unblock real-work integration.

## P4 · Tools, editing and real repositories

- [ ] **T33 · Resolve project paths**\
  Needs T06, T31 · `work` · `src/harness/workspace/`, `tests/integration/`\
  Resolve project files and report ambiguous or stale paths. Handle links, junctions, Unicode and concurrent edits without silently changing the wrong file. This is application-level path handling, not a filesystem sandbox for host commands.

- [ ] **T34 · Supervise tools and descendants**\
  Needs T25, T33 · `security` · `src/harness/tools/`, `tests/security/`\
  Centralize local tool invocation, typed schemas, output capture, deadlines and cancellation. Test launch failures, child trees and process cleanup. Run commands with normal user-account access and report their exit status and side effects honestly.

- [ ] **T35 · Inspect a dirty project**\
  Needs T23, T33 · `work` · `src/harness/workspace/`, `tests/fixtures/`\
  Record Git index and working-tree state separately, including relevant untracked inputs, build flags and exclusions. Repeat on a non-Git directory. Detect changes during inspection and preserve unrelated user work.

- [ ] **T36 · Represent alternative edits**\
  Needs T34, T35 · `work` · `src/harness/workspace/`, `tests/security/`\
  Keep competing proposals as diffs or in-memory changes against known file revisions. Apply the selected edits directly to the chosen project, detect conflicts and preserve unrelated modifications. Do not require worktrees, overlays or separate workspace copies.

- [ ] **T37 · Stream and index authorized sources**\
  Needs T15, T28, T35 · `context` · `src/harness/context/`, `providers/`, `tests/fixtures/`\
  Implement checked byte ranges, encoding, hierarchy, lexical and FTS5 search, coverage and fallback for §5 formats. Process a generated supported stream larger than RAM with bounded resident memory. Verify Markdown fences, malformed documents and unreadable spans without silent truncation.

- [ ] **T38 · Resolve semantic source locations**\
  Needs T34, T37 · `context` · `providers/`, `src/harness/context/`\
  Qualify a structural parser and C/C++ semantic provider using actual build flags. Translate negotiated positions and track incremental revisions. Test duplicate symbols, Unicode, changed flags, stale replies and fallback without a language server.

- [ ] **T39 · Invalidate and rebuild evidence**\
  Needs T29, T37, T38 · `context` · `src/harness/context/`, `src/harness/store/`\
  Track complete dependencies, membership and absence queries. Insert a previously missing definition and invalidate consumers. Preserve unrelated findings only with proof. Verify full-coverage requests, compact prompt reconstruction, bounded aggregation and mandatory joint escalation.

- [ ] **T40 · Apply surgical project edits**\
  Needs T34, T36, T38 · `work` · `src/harness/workspace/`, `tests/integration/`\
  Support §9.1 typed edit operations, new files, revision and old-byte checks, disjoint parallel patches, conflicts and explicit whole-file permission. Edit a symbol in a file larger than context. Compare untouched bytes, encoding and line endings exactly.

- [ ] **T41 · Run integrated verification**\
  Needs T08, T34, T36 · `work` · `src/harness/verify/`, `providers/`, `tests/security/`\
  Execute build, test, debugging and benchmark commands directly on the host. Capture commands, exit status, logs, baseline and tested revision. Detect failing baselines and avoid treating model-generated success claims as test results. Label results that cannot be independently checked.

- [ ] **T42 · Review and recover direct edits**\
  Needs T24, T25, T40, T41 · `work` · `src/harness/workspace/`, `tests/integration/`\
  Show the resulting diff and preserve the Git index and unrelated changes. Record enough edit state to detect external changes and recover interrupted writes without silently overwriting newer content. Test conflicts, interruption and review in the direct project.

- [ ] **T43 · Implement MCP over local stdio**\
  Needs T31, T34 · `tools` · `src/harness/tools/`, `providers/`, `tests/integration/`\
  Pin protocol revisions. Negotiate and discover, validate calls and results, paginate, cancel, reconnect and reuse compatible instances. Support research through provider tools. Test one real server plus malformed messages, unsolicited callbacks, disconnect after mutation and bounded bulk loads. Never retry an unknown write blindly.

- [ ] **T44 · Unify providers and extensions**\
  Needs T34, T43 · `tools` · `src/harness/tools/`, `providers/`, `include/g4w/`\
  Map native and MCP tools to one revision and result contract. Implement a size/version-checked extension ABI and a local provider host. Swap a provider without rebuilding core. Test an incompatible DLL, provider crash and invalid provider patch; provider processes have normal host access.

- [ ] **T45 · Ship profiles and skills**\
  Needs T31, T44 · `tools` · `profiles/`, `skills/`, `src/harness/config/`\
  Implement profile inheritance, effective hashes, bounded Agent Skills discovery, safe references and registered templates. Ship procedures for exploration, decomposition, coding, debugging, testing, review, optimization and optional research. Swap a workflow, reject cycles and deny automatic scripts.

- [ ] **T46 · Route minimal capabilities**\
  Needs T11, T39, T45 · `tools` · `src/harness/tools/`, `src/harness/context/`\
  Resolve explicit, deterministic and cached mappings first. Add constrained routing for ambiguity, permission-checked lazy activation and compact schema injection. Test a malicious catalog, missing capability, oversize instructions and revoked routes. Compare overhead and selection failures.

- [ ] **T47 · Build the trusted terminal**\
  Needs T10, T26, T31 · `cli` · `src/cli/`, `tests/security/`\
  Implement native Unicode input, bracketed paste, multiline, history, resize, attachments, cancellation and nonblocking rendering. Separate approval input from content. Stream split escape sequences, fake prompts, bidi controls and slow output. Assert no unintended commands, grants or stalled completion.

- [ ] **T48 · Wire the coding loop and every §13 command**\
  Needs T30, T32, T42, T46, T47 · `cli` · `src/cli/`, `tests/integration/`\
  Connect natural-language goals to real discovery, proposal, tool, repair and verification requests. Cover goal focus, pause, resume, limits, task and quality inspection, diff review, skills, providers, model drain and reload, history, export, forget and exit. Test first Ctrl-C, stop alias, forced exit and one complete recorded terminal session.

- [ ] **T49 · Qualify internal daily use**\
  Needs T32, T39, T42, T46, T48 · `work` · `tests/integration/`, `benchmarks/harness/`\
  Run the PLAN walkthrough with a real model on C and C++ repositories and a non-Git fixture. Include direct edits, external edits, a missing tool and restart. Use a placement-qualified provisional model. Verify resulting bytes and capture time, cost, failures and the P4 decision.

## P5 · Search quality and verification

- [ ] **T50 · Scale multi-plan exploration**\
  Needs T49 · `graph` · `src/harness/graph/`, `skills/`, `tests/integration/`\
  Diversify decompositions, strategies and repair hypotheses. Exercise parent integration during child search, dormant branch resumption, sibling reuse and cross-plan combinations. Trace why every alternative was selected, deferred or pruned under the same objective.

- [ ] **T51 · Build the recursive verifier**\
  Needs T41, T49 · `work` · `src/harness/verify/`, `skills/`, `tests/fixtures/`\
  Derive independent checks per criterion, generate counterexamples, track scoped regressions and repeat noisy cases under recorded seeds. Inject intermittent failures and self-serving tests. Preserve conflicting evidence and prevent passing by selective reruns.

- [ ] **T52 · Compare and repair verified candidates**\
  Needs T50, T51 · `graph` · `src/harness/graph/`, `src/harness/verify/`\
  Enforce hard criteria before preferences. Compare under equivalent checks, surface incomparable candidates and requalify merged results. Interrupt winner replacement, change a premise and recover a pruned branch. Confirm local repair preserves unaffected facts and rejects stale passes.

- [ ] **T53 · Measure quality at increasing effort**\
  Needs T52 · `eval` · `benchmarks/harness/`, `benchmarks/inference/`\
  Run §15.5 depth, width, verifier and repair ablations, including max with ultra. Plot integrated success versus time and compute. Measure correlated errors, any-pass versus selected-pass, overhead and plateau. Keep oracle diagnostics separate from deployable results.

- [ ] **T54 · Select search defaults**\
  Needs T53 · `eval` · `profiles/`, `benchmarks/harness/`\
  Choose defaults on validation under P0 thresholds and publish rejected settings locally. Recheck harmful splits, useful depth, mandatory checks and stopping behavior. Record P5 go/no-go, unresolved quality losses and representative replay traces for optimization.

## P6 · Production inference

- [ ] **T55 · Freeze the production pairing**\
  Needs T05, T11, T54 · `gpu` · `src/inference/backend/`, `benchmarks/inference/`\
  Compare feasible qualified models, precision and slots against quality and useful throughput. Audit final weights, transfer behavior, effective context and memory reserves. Pin one default and a rollback manifest. Prove no silent offload or second resident model during switching.

- [ ] **T56 · Schedule mixed work safely**\
  Needs T27, T55 · `gpu` · `src/inference/`, `tests/stress/`\
  Implement bulk admission, pooled metadata, continuous batches, fair short/normal/long service, chunked prefill and reserved decode progress. Run thousands of operations with at least 1,024 live logical handles and slow consumers. Check starvation, queue saturation and resource reclamation.

- [ ] **T57 · Qualify exact prefix reuse**\
  Needs T39, T55 · `gpu` · `src/inference/`, `tests/integration/`\
  Cache rendered segments, boundary-safe tokens and compatible KV prefixes. Test fork, copy-on-write, position, authorization, adapters, steering identity, eviction, continuation and replay. Compare decisions, scores and generated histories against cold reference within declared tolerances.

- [ ] **T58 · Recover interrupted mixed batches**\
  Needs T56, T57 · `gpu` · `src/inference/`, `tests/stress/`\
  Track committed versus submitted positions, RNG, sampler and grammar state. Inject partial microbatch failure, cancellation, OOM and device loss. Discard unproven state and replay. Check output ordering, exactly one terminal per accepted live request and no duplicated visible tokens.

- [ ] **T59 · Tune from observed bottlenecks**\
  Needs T58 · `gpu` · `benchmarks/inference/`, `src/inference/`\
  Run §15.1 sweeps, including grouped decisions, output rows, cache pressure and provider overlap. Compare stock and tuned under identical semantics. Record P2 status before specialized work. Compare A–D and, if trained, E–F on validation. Keep stock when gains are unproven. Freeze tested settings and regression tolerances.

## P7 · Release qualification

- [ ] **T60 · Run the adversarial suite**\
  Needs T44, T48, T52, T58 · `security` · `tests/security/`, `tests/fuzz/`\
  Fuzz bounded parsers, schemas, edit anchors, transport frames and API sizes. Test malformed repositories and provider results, conflicting edits, transcript handling and terminal spoofing using dedicated fixtures. Retain minimized regressions and require clean static analysis and supported sanitizer runs. Do not claim host processes are sandboxed.

- [ ] **T61 · Run end-to-end fault injection**\
  Needs T49, T52, T58 · `store` · `tests/integration/`, `tests/stress/`\
  Kill the process at durable boundaries including artifact publication, patch application and incumbent reversal. Exhaust disk, interrupt migrations, change policy and remove a provider. Reconcile outcomes against the ledger. Verify resume or a precise safe blocker.

- [ ] **T62 · Prepare offline setup and operator guide**\
  Needs T02, T48, T55 · `cli` · `README.md`, `docs/`, `packaging/`\
  Document qualified prerequisites, trust, explicit model import and checksum verification, first goal, review, limits, interruption, backups, rollback and troubleshooting. Implement actionable preflight diagnostics. Follow the guide with missing weights, incompatible driver and no network.

- [ ] **T63 · Build a reproducible candidate**\
  Needs T59, T60, T61, T62 · `release` · `packaging/`, `cmake/`, CI configuration\
  Build a clean Release archive, runtime dependencies, providers, profiles, skills, examples, licenses, dependency inventory, symbols and checksums. Exclude private traces, secrets and unapproved weights. Rebuild from pinned inputs and explain or eliminate nondeterministic differences.

- [ ] **T64 · Test install, upgrade and rollback**\
  Needs T63 · `release` · `tests/packaging/`, `docs/`\
  Install as a standard user on a clean Windows machine without source or build cache. Run from a Unicode path offline. Upgrade a populated earlier candidate, interrupt migration, restore backup and roll back. Remove binaries without deleting projects or history.

- [ ] **T65 · Grade real work blind**\
  Needs T63 · `eval` · `benchmarks/harness/`, `tests/integration/`\
  Run packaged walkthrough and frozen release strata on untouched licensed repositories. Grade submitted hashes independently. Report absolute success, exclusions, uncertainty, cost, failures and comparison with frozen controls. Reject unmet floors and do not tune against this holdout.

- [ ] **T66 · Soak the exact candidate**\
  Needs T63 · `release` · `tests/stress/`, `benchmarks/inference/`\
  Run 24–72 hours on the reference machine with mixed goals, large history, pressure, cancellation and restart. Log bounded queues, handle growth, thermal behavior, WAL, memory trends and progress. Investigate growth and repeat affected tests after changes.

- [ ] **T67 · Audit each release gate**\
  Needs T64, T65, T66 · `release` · `docs/release/`, `tests/`\
  Reconcile the direct-host direction with the still-unmodified §16 specification before a release claim. Audit the resulting gates with current build and environment hashes, commands, logs and reviewer disposition. Check outstanding defects, blocked experiments, thresholds and rollback; do not treat simulated results as real-target evidence.

- [ ] **T68 · Prepare the first usable release**\
  Needs T67 · `release` · `packaging/`, `docs/release/`\
  Assemble the audited archive, checksum, release notes, known limitations, qualified matrix, redacted results and rollback guide. Verify the final archive hash against T63 and repeat a clean smoke run. Leave external publication to explicit authorization.

## P7 comparison and P8 research

- [ ] **T69 · Run the frontier comparison when authorized**\
  Needs T19, T54 · `research` · `benchmarks/sonnet/`, `benchmarks/harness/`\
  Pin the comparator, API version, inputs, cost ceiling and allowed data. Run §15 matched controls or record an access blocker. Report uncertainties, strata and absolute gaps. No Sonnet-relative milestone without the actual approved comparison.

- [ ] **T70 · Plan subsequent policy experiments**\
  Needs T21, T54 · `research` · `training/`, `benchmarks/harness/`\
  Use observed failures to choose one experiment and preregister promotion and rollback criteria on fresh splits. Compare expert iteration, preference learning, steering or recursive RL only when justified. Keep model and data provenance and reject unsupported claims.
