# g4w first release plan

**Target** · First usable local Windows coding agent, operating directly in the user's chosen project and on their machine.\
**Direction change** · The user removed isolated workspaces and OS sandboxing from the plan. [SPEC.md v2.5](SPEC.md) still requires them; that specification has not been revised in this documentation-only change. The direct-host plan below supersedes those conflicting requirements for planning and requires a later specification update before the documents agree.\
**Execution** · [TASKS.md](TASKS.md) holds status and dependencies. [AGENTS.md](AGENTS.md) tells contributors how to work. Each completed backlog task gets its own local Git commit with its task ID, changes and verification evidence.

## 1. What a user must be able to do

Install a versioned archive on Windows 11 x64, select one verified local model, open an existing project, and ask for a real change in natural language. g4w investigates, edits the project directly, and runs its tools, builds and tests as normal local processes under the user's account. The user can inspect the resulting diff and evidence. Commands have the same access as that account; g4w does not claim a sandbox or an isolated workspace.

The reference machine has an RTX 4070 with 12 GB of VRAM and 32 GB of RAM. Qualify **C and C++ projects using CMake and CTest first**. This is a release test focus. Keep the core language-neutral and support the structural, text, log and streaming fallbacks in §5. Document exact qualified compiler, provider and model combinations. Other languages receive only the capabilities supported by their installed providers.

### The release walkthrough

Run this with the packaged executable, real inference, qualified providers and a standard user account. Use dedicated test fixtures for destructive checks and keep evaluation fixtures separate from held-out repositories.

1. **Start offline.** Follow the quick start with local artifacts, no source tree on the machine and no network. Verify model identity, device placement, available resources, effective policy, toolchain and index status. A missing or mismatched prerequisite must give an actionable diagnostic before work starts.
2. **Understand the project.** Open a dirty repository containing staged, unstaged and untracked files. Ask which callers rely on an API's error behavior. Inspect exact revisioned citations, unresolved references and coverage. Confirm no file or index changed.
3. **Make a real change.** Ask for a backwards-compatible API extension across a header, implementation, callers and tests. Compare at least two viable approaches in the qualification scenario. Inspect nested planning, evidence shared between plans, test failures and repairs. Run compilers and tests directly on the host.
4. **Interrupt and recover.** Pause with a candidate retained and another branch open. Quit, resume, then simulate a crash during a separate attempt. Confirm no duplicated side effect, lost counterexample or forgotten usage. Modify a relevant file externally and verify that stale conclusions and approvals cannot survive.
5. **Challenge the winner.** Introduce an authorized development regression that refutes the leading patch. Watch the prior result lose qualification, a pruned branch reopen and a repaired candidate pass independent integrated checks. Keep hidden grading outside this loop.
6. **Review the result.** Inspect the working-tree diff, test evidence, exclusions and residual risks. Preserve unrelated edits and the Git index. The running agent must leave the user's repository uncommitted and unpushed unless explicitly authorized.

Also qualify a non-Git folder, a failing build at baseline, an unsupported semantic provider, an ambiguous requirement, an explicitly exhausted budget, a revoked grant, a cancellation and a goal with no verified result. An honest blocker is the expected outcome in some cases.

## 2. Implementation decisions

Use a modular C17 monolith. Keep a single graph implementation from the first recursive fixture through production. An agent is a role on a task. A logical tree can span many more nodes than fit in memory. The backend sees only bounded work.

| Owner | Planned location | Contract to stabilize first |
|---|---|---|
| Shared primitives | `include/g4w/`, `src/core/` | Checked sizes, immutable buffers, IDs, errors, cancellation, clocks and bounded queues |
| Inference executor | `src/inference/` | Opaque handles, accepted items, retained inputs, revisions, completion ownership and replay |
| Goal controller | `src/harness/graph/` | Versioned AND/OR reductions, attempt selection, dependency invalidation and stopping obligations |
| Storage and retrieval | `src/harness/store/`, `src/harness/context/` | SQLite writer, immutable artifacts, scope, revisions, coverage, token budgets and recovery |
| Tool runner | `src/harness/tools/`, `providers/` | Typed local calls, native and MCP adapters, process lifetime, cancellation and evidence |
| Project editing and verifier | `src/harness/workspace/`, `src/harness/verify/` | Direct project edits, expected-byte checks, diff inspection, tests and comparison |
| User interface | `src/cli/`, `profiles/`, `skills/` | User input, observable progress, controls, diff review and replaceable procedures |
| Independent evaluation | `tests/`, `benchmarks/`, `training/` | Deterministic fixtures, hidden grading, reproducible traces and optional offline training |

These are planned ownership boundaries inside the targets defined by §2. Start with private modules. Promote types to shared headers only where another target consumes them.

### How one change moves through the system

- **Capture** the goal, acceptance criteria, toolchain and current project state. Establish baseline failures before attributing a regression to a change.
- **Plan recursively.** Ask small local questions about missing evidence, obligations and interactions. Prefer fine responsibilities, including in the planner and verifier. Keep coupled invariants together. Generate competing partitions when initial assumptions matter.
- **Expand lazily.** AND requires every mandatory obligation and a combined check. OR compares eligible alternatives under one contract. A parent can integrate a pinned provisional winner while alternatives continue. Retain cursors, assumptions, bounds and shared consumers.
- **Execute** through typed requests. Use deterministic operations when reliable. Batch homogeneous decisions without allocating a graph node or GPU sequence per row. Build every prompt from authorized evidence. Record missing context and escalate explicitly.
- **Challenge and repair.** Generate tests from requirements, seek counterexamples and repeat uncertain measurements under declared rules. Reopen affected ancestors and invalid pruning decisions. Carry forward unaffected results. Compare verified quality first and cost among comparable outcomes.
- **Conclude** under §3.3. Persist the comparison and resulting diff. Report satisfied and outstanding criteria, rejected alternatives, costs and stopping evidence.

## 3. Delivery sequence

The task graph permits independent work where dependencies allow it. Use fixtures to test behavior without requiring a separate execution workspace. The current §16 security rows still describe the old isolation model and must be reconciled in a future specification revision.

| Stage | Tasks | Demonstration and decision |
|---|---|---|
| P0 · Feasibility | T01–T09 | Run the compiler and tests directly on the host, inspect stock inference placement, and replay a measured baseline on the target machine |
| P1 · Recursive proof | T10–T18 | Complete a real-model fixture through the native adapter. Show a failed plan, competing solution, refutation and useful repair. Compare against direct, coarse and fixed-split controls |
| P2 · Policy experiment | T19–T21 | Freeze the protocol, isolate the source of failures and run early specialization experiments. Record a continue, revise or stop decision before major backend specialization |
| P3 · Durable core | T22–T32 | Restart during a deep search with a full frontier, recover the best candidate, preserve quotas and isolate project memory |
| P4 · Real work | T33–T49 | Complete the walkthrough in a real project with direct edits, host tools, diff review and reliable process cleanup |
| P5 · Quality | T50–T54 | Challenge candidates across task families. Separate weak generation, bad selection, missed evidence and integration failures. Choose defaults from validation results |
| P6 · Hardware qualification | T55–T59 | Replay measured workloads, freeze a model and backend, compare against stock and retain a safe configuration. Ship upstream when specialization lacks evidence |
| P7 · Release | T60–T68 | Verify installation, recovery, real work, sustained load and the reconciled direct-host release gates against the same release candidate |

**Bootstrap order.** After T01, build the dependency and compiler path in T02, shared primitives in T03 and independent fixtures in T07. T04–T05 assess inference, and T06 establishes ordinary host execution. Start the deterministic graph against mocks where practical. T15 supplies evidence assembly to T14, so follow the listed prerequisites even when the task number is higher.

**P0 decision.** T01–T09 have recorded task evidence. The direct stock baseline did not meet its minimum on the public fixtures, so this pairing and workflow are not qualified for release. Continue with P1's recursive proof as an experiment; improve and reevaluate the direct workflow before claiming it meets the minimum. The stock input embedding remains on CPU, and physical GPU residency and transfer behavior under pressure are unverified. Host tools run with the user's permissions. See T09 and the frozen baseline for details.

**What may overlap.** Start build, fixture design and stock-backend inspection early. Once the operation vocabulary stabilizes, storage, providers and CLI work can proceed alongside offline training. Serialize GPU experiments on the reference card. Reuse P1's native adapter and graph. Replace temporary in-memory storage behind its interface and run the same contract suite against both stores.

**What can block shipping.** A failed full-device qualification blocks that model/backend pairing. No available pairing, no verified end-to-end workflow or missing evidence for the direct-host contract blocks release. Report the unresolved specification mismatch; do not describe host execution as confined. A research failure alone cannot force an unqualified model into the product.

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

Keep a release matrix keyed by the task, test, exact build, model and provider hashes, fixture revision, command, outcome and redacted evidence location. Record the unresolved §16 specification differences. Store large private traces outside version control. A mock run can demonstrate a contract. Hardware, provider interoperability and the 24–72 hour soak require the actual target environment. Invalidate affected records when inputs change.

Deliver a reproducible x64 archive with runtime dependencies, approved provider launchers, profiles, skills, example configuration, model manifest, licenses, checksums and quick start. Use explicit model acquisition and local import. Keep weights outside the archive by default. Test installation, upgrade from a previous candidate, backup, rollback, interrupted migration, history export and removal while preserving user repositories. Give the user clear instructions for missing prerequisites and unsupported integrations.

## 5. Research boundary

Run the P2 comparison before investing in specialized kernels. An untrained qualified model can ship under §16.1. Record unavailable training or external evaluation honestly. A missing experiment cannot support a performance claim. The runtime works offline without training dependencies, remote inference or a paid API.

Keep steering, custom paged KV, new CUDA kernels, richer workflow syntax, optional remote MCP transport, preference learning and recursive RL behind separate evidence and compatibility decisions. P8 begins from documented failures and fresh holdouts. Do not reserve first-release engineering capacity for speculative optimizations while a real-work path remains incomplete.
