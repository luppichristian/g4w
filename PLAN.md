# g4w first release plan

**Target** · First usable Windows release against [SPEC.md v2.5](SPEC.md).\
**Starting point** · Specification and planning documents only. All builds, commands, benchmarks and release checks below are planned.\
**Execution** · [TASKS.md](TASKS.md) holds status and dependencies. [AGENTS.md](AGENTS.md) tells contributors how to work. Each completed backlog task gets its own local Git commit with its task ID, changes and verification evidence.

## 1. What a user must be able to do

Install a versioned archive on a clean Windows 11 x64 machine, select one verified local model, open an existing checkout, and ask for a real change in natural language. Walk away while g4w investigates, tries alternatives, builds and tests. Return after a restart, inspect the evidence and exact diff, and apply only the reviewed result. The user keeps control of the working tree, network and external effects.

The reference machine has an RTX 4070 with 12 GB of VRAM and 32 GB of RAM. Qualify **C and C++ projects using CMake and CTest first**. This is a release test focus. Keep the core language-neutral and support the structural, text, log and streaming fallbacks in §5. Document exact qualified compiler, provider and model combinations. Other languages receive only the capabilities supported by their installed providers.

### The release walkthrough

Run this with the packaged executable, real inference, qualified providers and a standard user account. Keep development fixtures separate from held-out repositories. Use a disposable copy even for the final destructive tests.

1. **Start offline.** Follow the quick start with local artifacts, no source tree on the machine and no network. Verify model identity, device placement, available resources, effective policy, toolchain and index status. A missing or mismatched prerequisite must give an actionable diagnostic before work starts.
2. **Understand the project.** Open a dirty repository containing staged, unstaged and untracked files. Ask which callers rely on an API's error behavior. Inspect exact revisioned citations, unresolved references and coverage. Confirm no file or index changed.
3. **Make a real change.** Ask for a backwards-compatible API extension across a header, implementation, callers and tests. Compare at least two viable approaches in the qualification scenario. Inspect nested planning, evidence shared between plans, test failures and repairs. Compilers run only in authorized isolation.
4. **Interrupt and recover.** Pause with a candidate retained and another branch open. Quit, resume, then simulate a crash during a separate attempt. Confirm no duplicated side effect, lost counterexample or forgotten usage. Modify a relevant file externally and verify that stale conclusions and approvals cannot survive.
5. **Challenge the winner.** Introduce an authorized development regression that refutes the leading patch. Watch the prior result lose qualification, a pruned branch reopen and a repaired candidate pass independent integrated checks. Keep hidden grading outside this loop.
6. **Review and publish locally.** Inspect the candidate, test evidence, exclusions and residual risks. Deny one application and confirm unchanged workspace bytes. Approve a fresh diff, verify the resulting bytes and untouched user state, then exercise discard on another candidate. The running agent must leave the user's repository uncommitted and unpushed unless explicitly authorized.

Also qualify a non-Git folder, a failing build at baseline, an unsupported semantic provider, an ambiguous requirement, an explicitly exhausted budget, a revoked grant, a cancellation and a goal with no verified result. An honest blocker is the expected outcome in some cases.

## 2. Implementation decisions

Use a modular C17 monolith. Keep a single graph implementation from the first recursive fixture through production. An agent is a role on a task. A logical tree can span many more nodes than fit in memory. The backend sees only bounded work.

| Owner | Planned location | Contract to stabilize first |
|---|---|---|
| Shared primitives | `include/g4w/`, `src/core/` | Checked sizes, immutable buffers, IDs, errors, cancellation, clocks and bounded queues |
| Inference executor | `src/inference/` | Opaque handles, accepted items, retained inputs, revisions, completion ownership and replay |
| Goal controller | `src/harness/graph/` | Versioned AND/OR reductions, attempt selection, dependency invalidation and stopping obligations |
| Storage and retrieval | `src/harness/store/`, `src/harness/context/` | SQLite writer, immutable artifacts, scope, revisions, coverage, token budgets and recovery |
| Capability broker | `src/harness/tools/`, `providers/` | Typed calls, grants, isolation, native and MCP adapters, cancellation and evidence |
| Workspace and verifier | `src/harness/workspace/`, `src/harness/verify/` | Dirty snapshots, anchored patches, isolated trials, protected outcomes, comparison and journaled application |
| User interface | `src/cli/`, `profiles/`, `skills/` | Trusted input, observable progress, controls, staged review and replaceable procedures |
| Independent evaluation | `tests/`, `benchmarks/`, `training/` | Deterministic fixtures, hidden grading, reproducible traces and optional offline training |

These are planned ownership boundaries inside the targets defined by §2. Start with private modules. Promote types to shared headers only where another target consumes them.

### How one change moves through the system

- **Capture** the goal, acceptance criteria, policy, toolchain and snapshot. Establish baseline failures before attributing a regression to a candidate.
- **Plan recursively.** Ask small local questions about missing evidence, obligations and interactions. Prefer fine responsibilities, including in the planner and verifier. Keep coupled invariants together. Generate competing partitions when initial assumptions matter.
- **Expand lazily.** AND requires every mandatory obligation and a combined check. OR compares eligible alternatives under one contract. A parent can integrate a pinned provisional winner while alternatives continue. Retain cursors, assumptions, bounds and shared consumers.
- **Execute** through typed requests. Use deterministic operations when reliable. Batch homogeneous decisions without allocating a graph node or GPU sequence per row. Build every prompt from authorized evidence. Record missing context and escalate explicitly.
- **Challenge and repair.** Generate tests from requirements, seek counterexamples and repeat uncertain measurements under declared rules. Reopen affected ancestors and invalid pruning decisions. Carry forward unaffected results. Compare verified quality first and cost among comparable outcomes.
- **Conclude** under §3.3. Persist the comparison and winning candidate together. Report satisfied and outstanding criteria, rejected alternatives, costs and stopping evidence. Completion of a goal and permission to apply its result are separate decisions.

## 3. Delivery sequence

The task graph permits independent work where dependencies allow it. These milestones establish the order of integration. The first two produce experiments confined to fixtures. A packaged candidate must pass every mandatory §16 row before release.

| Stage | Tasks | Demonstration and decision |
|---|---|---|
| P0 · Feasibility | T01–T09 | Replay a frozen baseline on stock inference. Prove tensor placement and actual compiler confinement or record the precise blocker. Resolve unsafe tool execution before running generated code |
| P1 · Recursive proof | T10–T18 | Complete a real-model fixture through the native adapter. Show a failed plan, competing solution, refutation and useful repair. Compare against direct, coarse and fixed-split controls |
| P2 · Policy experiment | T19–T21 | Freeze the protocol, isolate the source of failures and run early specialization experiments. Record a continue, revise or stop decision before major backend specialization |
| P3 · Durable core | T22–T32 | Restart during a deep search with a full frontier, recover the best candidate, preserve quotas and isolate project memory |
| P4 · Real work | T33–T49 | Complete the walkthrough on disposable real repositories. This is the first internal daily-use candidate. Permit live application only after the transaction and security tests pass |
| P5 · Quality | T50–T54 | Challenge candidates across task families. Separate weak generation, bad selection, missed evidence and integration failures. Choose defaults from validation results |
| P6 · Hardware qualification | T55–T59 | Replay measured workloads, freeze a model and backend, compare against stock and retain a safe configuration. Ship upstream when specialization lacks evidence |
| P7 · Release | T60–T68 | Verify security, installation, recovery, real work, sustained load and every mandatory gate against the same release candidate |

**Bootstrap order.** After T01, build the dependency and compiler path in T02, shared primitives in T03 and independent fixtures in T07. T04–T05 and T06 probe the two largest feasibility risks. Start the deterministic graph against mocks in parallel where practical. T15 supplies evidence assembly to T14, so follow the listed prerequisites even when the task number is higher.

**What may overlap.** Start build, fixture design, stock-backend inspection and sandbox probes early. Once the operation vocabulary stabilizes, storage, providers and CLI work can proceed alongside offline training. Serialize GPU experiments on the reference card. Reuse P1's native adapter and graph. Replace temporary in-memory storage behind its interface and run the same contract suite against both stores.

**What can block shipping.** A failed isolation probe blocks that execution path. A failed full-device qualification blocks that model/backend pairing. Try another qualified implementation and rerun the affected gates. No available pairing, no verified end-to-end workflow or any missing mandatory evidence blocks release. A research failure alone cannot waive a runtime gate or force an unqualified model into the product.

## 4. Qualification and evaluation

### Workloads and decisions

Use versioned, licensed repositories with clean reset procedures. Keep development, validation and blind evaluation separate by repository, family and lineage. Pin each task's visible inputs, tool permissions, baseline diagnostics, required changes, forbidden changes, independent checks, statistical rules and censoring policy before tuning.

| Workload | Evidence needed for a real result |
|---|---|
| Repository explanation | Exact spans, correct caller relationships, unresolved references and no mutations |
| Bug repair | Reproduce the failure, pass an independent reproducer after repair, preserve existing behavior |
| Cross-file feature or refactor | API compatibility, updated dependents, build matrix and integrated tests |
| Optimization | Equivalent outputs and invariants, stable measurements over a controlled baseline, uncertainty reported |
| Long-running search | Productive deep planning, retained alternatives, scoped recovery, valid termination and transparent cost |

Use §15 configurations A–G. Measure stock basic versus stock recursive first. Separate depth, width, verifier effort and repair reuse. Compare quality-oriented runs as well as matched time or measured compute. Report actual utilization, failures, all replayed work and observed candidate selection errors. Blind grades attach only to frozen submissions.

**Release rule.** Before tuning, record minimum acceptable success by supported workload, maximum tolerable regressions, memory envelopes and latency expectations from the P0 baseline. Give each threshold a named fixture, measurement method and evidence location. No release with unset thresholds or failing required strata. The walkthrough must pass on a clean install. Any confirmed unauthorized effect, silent data loss, false verified status or disclosure across scopes blocks shipping. No claim of Sonnet parity follows from shipping.

### Evidence and packaging

Keep a release matrix keyed by the §16 row, task, test, exact build, model and provider hashes, fixture revision, command, outcome and redacted evidence location. Store large private traces outside version control. A mock run can demonstrate a contract. Hardware, confinement, provider interoperability and the 24–72 hour soak require the actual target environment. Invalidate affected records when inputs change.

Deliver a reproducible x64 archive with runtime dependencies, approved provider launchers, profiles, skills, example configuration, model manifest, licenses, checksums and quick start. Use explicit model acquisition and local import. Keep weights outside the archive by default. Test installation, upgrade from a previous candidate, backup, rollback, interrupted migration, history export and removal while preserving user repositories. Give the user clear instructions for missing prerequisites and unsupported integrations.

## 5. Research boundary

Run the P2 comparison before investing in specialized kernels. An untrained qualified model can ship under §16.1. Record unavailable training or external evaluation honestly. A missing experiment cannot support a performance claim. The runtime works offline without training dependencies, remote inference or a paid API.

Keep steering, custom paged KV, new CUDA kernels, richer workflow syntax, optional remote MCP transport, preference learning and recursive RL behind separate evidence and compatibility decisions. P8 begins from documented failures and fresh holdouts. Do not reserve first-release engineering capacity for speculative optimizations while a real-work path remains incomplete.
