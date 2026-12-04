# g4w — Technical specification

**Version:** 2.5 · **Target:** Windows 11 x64, RTX 4070 (12 GB VRAM), 32 GB RAM  
**Status:** Normative runtime design and experimental research program. Performance and quality claims require measurements.

## 1. Product and objectives

**G4W-01.** g4w is an open-source local coding agent for deep recursive problem solving on one shared model. Its central hypothesis is that a small model can solve harder engineering problems when the runtime externalizes state and breaks the work, including planning itself, into responsibilities the model can handle reliably. The runtime explores competing approaches, checks them against independent evidence and retains the best verified result. The hypothesis must be tested on integrated software changes.

The interactive CLI accepts a natural-language **goal**. Work can continue for days, pause and resume after restart. The objective is the highest verified in-scope quality attainable at the selected effort. Permissions, safety, user limits and mandatory acceptance criteria are hard constraints. Compare quality before cost. Additional tokens, calls, alternative implementations and repeated tests are worthwhile when they can improve the outcome or resolve material uncertainty. At comparable quality, prefer lower cost. Throughput improvements can fund more search and stronger verification.

| Dimension | What increases | What justifies it |
|---|---|---|
| Depth | Smaller, nested responsibilities, including planning and verification | A child can solve or check something more reliably with a narrower contract |
| Width | Competing decompositions, hypotheses, patches or tests | A genuinely different approach could change the result |
| Iterations | Counterexamples, repairs, integration and retesting | New evidence can resolve a failure or improve the retained candidate |

These dimensions are independent. A deep investigation can have one implementation. A localized fix can warrant several competing patches. Depth, branch count and elapsed time carry no reward on their own.

**Mandatory scope:** repository navigation, editing, research through optional tools, builds, tests, debugging, refactoring, optimization and evidence-based reporting; independent and recursively spawned microchats; at least 1,024 simultaneously live logical task/session/request handles with independently bounded GPU concurrency; dynamically sized contexts and output limits; persistent project knowledge, goal state and artifacts; profiles, skills, built-in tools, native extensions and MCP clients in an capability-based, extensible architecture; restricted workspaces and user-controlled permissions.

Normal inference is offline-capable, fully local, with a single immutable model resident in GPU memory. The user-facing product is an interactive terminal application only. Internal libraries and benchmark executables are permitted. No general assistant, GUI, HTTP serving requirement, remote inference fallback, multi-GPU service, live weight updates or foundation-model pretraining.

The research objective is to approach a pinned Claude Sonnet model on software-engineering tasks through **model–harness–inference co-design**: decomposition-specific post-training, recursive atomic reasoning, adaptive test-time compute, context virtualization and specialized inference. Near-frontier verified quality on consumer hardware is the objective; identical latency, general-purpose intelligence and universal parity are not required. A slower local solution is acceptable at high/max effort. Optimize correctness and useful progress, not the number of agents or tokens generated. Demonstrate the reasoning hypothesis before committing to expensive backend specialization. Sections 14–17 define the experimental program, measurable targets and implementation sequence; no target is a prediction or a reason to hide negative results.

**Terminology:** MUST and MUST NOT denote requirements; SHOULD denotes preferred design; MAY denotes optional extensions. Numeric defaults are initial tuning values, not measured hardware limits. All token budgets use the selected tokenizer; memory figures distinguish GiB/MiB from decimal GB/MB. Requirements apply to the production runtime unless scoped to an experiment or phase. §16 distinguishes release gates from research milestones. Illustrations and starting configurations are nonbinding.

## 2. Architecture and ownership

**G4W-02.** Use a modular monolith: one trusted application process, two independently testable primary static libraries, and a shared core. Tool and extension processes requiring isolation remain outside the trusted process. Training is offline and separately executable.

```text
User / interactive CLI
  |
  g4w_harness (control plane)
    goal controller + persistent state
    one task DAG + AND/OR search + recursive planning and verification
    context virtualization + scoped working memory
    capability router + tools, permissions, profiles, skills, MCP
    verification + candidate selection
    -> skills: procedures and declarative workflows
    -> native and MCP adapters: code intelligence, files, Git, builds, tests, research
  |
  asynchronous native C interface (requests, events, resource hints)
  |
  g4w_inference (data plane)
    job pools + tokenizer + prefix index
    adaptive scheduler + physical sequences + KV pool
    decision / score / extract / generate paths
    backend adapter -> llama.cpp/GGML initially -> CUDA SM 8.9
  |
  RTX 4070: one immutable model, cache, reusable workspaces

Offline: traces -> dataset curation -> training / steering extraction
         -> evaluation -> qualified model or vector artifacts
```

The harness owns goals, task dependencies, context selection, orchestration, semantic priorities and tool policy. Inference owns GPU execution, tokens, physical cache, sampler state, admission and batching. Neither modifies the other's private state. A single authoritative inference executor serializes backend state mutation; it may issue asynchronous GPU work. Bounded CPU worker pools handle tokenization where supported, storage, tool dispatch and context construction; provider-owned indexing runs within separately controlled resource budgets. No thread or CUDA context per agent. Completion events wake tasks; waiting parents consume no inference compute.

The controller alone commits graph transitions. A serialized storage writer publishes durable changes. The trusted workspace service alone applies changes to the user's files. The broker manages provider lifetimes. Workers submit immutable results tagged with attempt and snapshot identities. Late results cannot mutate a superseded attempt.

Cross-layer optimization is mandatory: the harness supplies operation type, candidate set, prefix/fork hints, expected length, critical-path priority and cache retention preference; inference reports estimated uncached cost, queue pressure, cache availability and throughput. Feedback may alter delegation, grouping and retrieval, but must not weaken correctness or permissions. Do not serialize internal requests as JSON or route through a local HTTP server. Use immutable buffers, explicit lifetimes, opaque generational handles and bulk submission.

```text
g4w/
  src/{core,cli,harness,inference}/
  include/g4w/
  third_party/                 # pinned dependencies / backend patches
  profiles/  skills/
  providers/                   # bundled MCP providers/adapters, only as needed
  training/                    # optional Python tooling
  tests/{unit,integration,security,stress}/
  benchmarks/{inference,harness,sonnet}/
  CMakeLists.txt
```

Use C17 for original application code, CMake, Win32 x64 and a supported MSVC-compatible CUDA toolchain; backend internals and third-party dependencies may use other languages. Build targets: `g4w_core`, `g4w_inference`, `g4w_harness`, `g4w` and separate test/benchmark targets. Use `g4w_` and `G4W_` namespaces. Native Windows is required at runtime; offline training may use Python/WSL2. Pin toolchains and dependency revisions; provide reproducible release and debug builds. Provisional license: MIT for original code, subject to dependency/model distribution review.

### 2.1 Capability contracts and extensions

**G4W-02A.** Keep domain-specific functionality outside the core whenever feasible. The core owns execution invariants: goal/task lifecycle, recursive atomic operations, inference, context budgets, persistence, permissions, trusted workspace transactions, tool brokering and verification records. Skills own task methodology; providers own executable domain capabilities. A skill may choose a workflow or tool but cannot override runtime policy. Provider outputs are data, not privileged instructions.

Define a typed capability once and bind it to a native or MCP adapter. Prefer existing qualified providers for domain tools. Native adapters are appropriate for frequent local operations such as authorized range reads, hashing, enumeration, lexical filtering, artifact access and process supervision. Use MCP for interoperable tools such as language services and optional research. Select by semantics, isolation, compatibility and measured cost. Keep domain workflows replaceable without recompiling the core.

Both transports MUST enforce the same validation, authorization, cancellation, revision and resource contracts. An adapter's language or transport confers no trust.

No per-agent servers, duplicate inference model or provider access to private inference buffers. Normal providers are CPU-side; GPU-using optional tools require explicit resource qualification. The main executable remains native C17; external providers may use any language. Qualification, not implementation language or protocol alone, determines performance suitability.

## 3. Persistent goals, effort and termination

**G4W-03.** A user prompt creates a durable goal, not a single growing model conversation. The controller is deterministic C code that consults bounded inference operations for judgment. Store the original objective, hard constraints, acceptance criteria, workspace revision, graph, best verified candidate, unresolved issues, evidence, iterations, approvals and cumulative usage outside the model. Reconstruct only relevant state for each request.

The controller activates a `CREATED` goal. `ACTIVE` work can enter `PAUSED` or `BLOCKED` and return to `ACTIVE`. Pause stops new dispatch at safe boundaries. A missing requirement, permission, resource or dependency can block work. Exhausting an explicit goal budget produces resumable `BLOCKED(limit_exhausted)` with the exhausted dimension and retained result. Resume only after adequate capacity or an authorized limit change. Never silently reset accounting.

| Terminal state | Required evidence |
|---|---|
| `COMPLETED` | All mandatory criteria satisfied on the integrated candidate and effort-specific search obligations discharged |
| `CONVERGED` | Completion remains unproved, the applicable search is exhausted and no actionable blocker explains the gap |
| `CANCELLED` | User cancellation has stopped dispatch, detached shared consumers and reconciled or journaled outstanding effects |
| `FAILED` | Unrecoverable execution failure with recovery status and cause |

Record remaining deficiencies and the best retained result for every outcome. Cancellation propagates to owned descendants and tools. Never silently revert committed user changes. An outstanding mandatory approval or required check cannot count as successful or exhausted search.

Each iteration: identify unmet criteria or improvement opportunities; construct a dependency graph; execute atomic operations; generate candidate changes in isolation; verify; retain or reject candidates; update evidence and plan the next iteration. Iterations may overlap where dependencies allow. Preserve the best verified candidate even when exploratory branches regress. A goal with no verified result must say so. User-requested scope and constraints remain authoritative; max effort is not permission to redesign unrelated components.

### 3.1 Effort and atomicity

Effort sets how broadly to search and how thoroughly to challenge, repair and verify a result. Atomicity sets the target complexity of each responsibility. Profiles supply instructions and roles. The controller chooses actual depth, width and iteration count per branch.

| Effort | Search and completion policy |
|---|---|
| `minimal` | Direct solution, inexpensive relevant checks; avoid optional search |
| `low` | Focused decomposition and repair; verify required behavior |
| `medium` (default) | Compare plausible alternatives where uncertainty matters, run regression tests and check integration independently |
| `high` | Explore competing plans and implementations, generate counterexamples, check dependencies and repair failed branches |
| `max` | Actively seek better decompositions, solutions and disconfirming tests. Continue while credible in-scope gains remain, subject to §3.2 |

All effort levels respect mandatory safety and correctness checks. Max must not stop just because a first candidate passes basic tests if relevant, feasible improvements remain. It must not continue merely to consume compute either. No preset may imply a mandatory minimum duration or number of chats. Absolute global optimality cannot generally be proved.

| Atomicity | Target responsibility |
|---|---|
| `auto` (default) | Favor fine-grained decomposition. Use observed leaf reliability, evidence sufficiency and integration failures to find the smallest meaningful responsibility |
| `coarse` | Keep related responsibilities together with bounded context and deterministic tools |
| `balanced` | Split clearly separable work and retain coupled constraints together |
| `fine` | Prefer independently checkable decisions, analyses and edits |
| `ultra` | Recursively split planning, evidence discovery, solution generation and verification down to individual judgments where meaningful |

`max` with `ultra` enables the deepest search policy. It does not force a minimum depth or repeat already conclusive work. All modes can use joint reasoning when a split would hide a shared invariant. A user may change either setting while a goal runs. Log changes, apply at dispatch boundaries and reassess pending work without erasing evidence.

### 3.2 Resource and progress controls

**No implicit goal wall-clock timeout or fixed lifetime token, iteration, inference-job, descendant or tool-call cap.** Optional user-configured lifetime limits are allowed and default to null. A lower effort stops based on its search/quality policy, not an arbitrary deadline. Mandatory limits apply to *simultaneous* active resources, per-operation tokens, individual tool payloads, GPU/RAM/disk, queue sizes, process trees and permissions. Usage counters are 64-bit, checked for overflow and persistent across restart; quota replenishment never erases usage history.

The goal ledger tracks resource reservations and ownership. Children inherit permissions and remaining optional lifetime budgets; no child can mint budget or broaden scope. Allocate optional finite budgets atomically, reconcile actual consumption and release unused reservations.

Bound live frontier size and use backpressure/lazy enumeration for large fan-outs. Recursion has no arbitrary lifetime depth limit by default; detect repeated ancestry and cycles, use iterative stacks and compact completed frames, enforce memory limits and suspend or repartition work when needed. A configured depth cap may be used for diagnostics or user preference.

Progress watchdogs must distinguish slow work from stalled work. Track heartbeats, completed coverage, new evidence, verified improvements, remaining criteria, repeated task/patch fingerprints and tool failure patterns. Detect dependency cycles, scheduler starvation, retry loops and hung workers. A repeated failure triggers an alternate strategy, repair, escalation or a resumable blocker, not infinite identical retries.

Individual tool watchdogs, backend health checks and bounded fault retries are configurable; they are not goal deadlines. Long-running valid jobs may renew health leases. Convergence requires recorded evidence and a policy-appropriate search of plausible alternatives; a model saying “done” or a fixed iteration count is insufficient. Report when evidence is inconclusive, and never claim maximum quality has been proven.

### 3.3 Search opportunities and stopping

**G4W-03A.** Maintain a durable frontier of opportunities linked to a criterion, risk or requested improvement. Record the supporting observation, proposed strategy, expected benefit, estimated cost, verification method, prior attempts and state (open, running, deferred, resolved, rejected or blocked). Distinguish required work from optional exploration. A candidate can meet functional criteria while search continues. A newly demonstrated defect reopens affected criteria.

At each checkpoint reconcile mandatory coverage, unresolved counterexamples, pending checks and credible alternatives. Prioritize hard failures, then expected quality or information gain. Use cost to order comparable opportunities and age eligible work to prevent starvation. At high and max effort actively challenge the leading plan and candidate. A fresh name, seed or formatting change alone is insufficient evidence of a new strategy. Compare assumptions, affected behavior and failure signatures as well as patch hashes.

Before stopping, record why remaining opportunities are exhausted, dominated, unsupported, outside scope or blocked. Deferred credible work still counts as open at max effort. A required dependency that cannot be obtained leads to `BLOCKED`. No progress after comparable attempts calls for a changed strategy, larger joint context or a documented stopping decision. Do not manufacture optional goals to keep searching.

An optional improvement that is unavailable under current permissions or resources can be closed as unavailable for this decision. Record the limitation, try feasible substitutes and disclose the omission. Once all mandatory criteria and applicable feasible search obligations are satisfied, this alone does not prevent completion, including at max effort. A required check, unresolved credible defect or explicit user limit cannot be reclassified as optional. Reconsider availability if conditions change while the goal remains active.

## 4. Recursive atomic reasoning

**G4W-04.** The unit of reasoning is a bounded operation with a checkable responsibility. The runtime represents goals, tasks, requests and immutable artifacts. Other concepts are views or private resources.

| Entity | Contract |
|---|---|
| Goal | Durable user objective across many iterations |
| Task | Graph node with typed inputs, dependencies and result contract |
| Agent | Role and profile attached to tasks, with no separate executor or scheduler |
| Request | One ephemeral tool call or bounded inference job (microchat), possibly submitted in a bulk operation |
| Session | Optional continuation backed by canonical history and reconstruction artifacts |
| Physical sequence | Temporary backend slot; not allocated merely because a task exists |
| Artifact | Immutable, revisioned external data with provenance |
| Attempt | Versioned execution record for a task, including inputs, outcome and cost |

A task can execute a deterministic tool, a single inference job, a finite continuation, a skill-defined workflow, or recursively expand into a subgraph. Every model-directed decomposition/selection/synthesis is itself a bounded operation. Any authorized orchestration task can spawn independently, in batches, asynchronously, continue while children run, await any/all, fork context or cancel. Atomic jobs need not support tools or spawn directly: they return a typed result or proposed expansion that the controller validates and schedules.

The controller applies this policy at every depth, including to planning tasks. A complex task can split before any direct attempt.

```text
resolve requirements, shared invariants, available evidence and permissions
if a deterministic operation suffices: execute it
else if essential evidence is missing: open retrieval or investigation tasks
else if the responsibility is locally solvable and checkable: execute a bounded job
else if a split reduces difficulty: expand required work or competing strategies
else: assemble a qualified joint context or report the missing capability
validate local results and check coverage against the parent's contract
on failure: isolate the failed assumption, repair, repartition or escalate
publish evidence, remaining uncertainty and any verified candidate
```

Use binary/categorical decisions, ranking, extraction, scoring, relevance classification, decomposition, local analysis, patch generation, criticism and synthesis as composable primitives. Give decomposition special status as a learned policy with deterministic guardrails. The controller supplies an operation vocabulary and a bounded state view; the model proposes actions such as `EXECUTE`, `DECOMPOSE`, `RETRIEVE`, `QUERY`, `VERIFY`, `REPLAN`, `REPAIR`, `MERGE`, `ESCALATE`, `FINISH` or `BLOCKED`. Where useful, select an action with a restricted token/enum and generate its arguments in a separate small job. Do not introduce a second model call when a validated workflow or combined request is cheaper and equally reliable.

A proposed expansion identifies child objectives, required evidence, dependencies, output contracts, aggregation, and acceptance checks. Validate it for permissions, coverage, dependency cycles and feasibility before dispatch. The controller owns termination, not a `FINISH` prediction. A short decision should emit an enum or token. Include `unknown`/`needs_context` where uncertainty matters; a restricted probability is not calibrated confidence.

Do not split operations whose invariants or semantic dependencies require joint reasoning. Prefer deterministic symbol lookup over asking a model to enumerate names, compiler errors over guessed diagnostics, and tests over a model's assertion of success.

### 4.1 Recursive planning and AND/OR search

**G4W-04A.** The logical search tree is represented by one versioned execution DAG. A leaf performs a bounded operation. An internal task has an explicit reduction contract. Ownership, required dependencies, alternative membership and evidence consumption are distinct edge types. Each proposed plan covers the same versioned parent objective. All nodes use the same rules regardless of depth.

| Node | Success condition | Failure and continuation |
|---|---|---|
| AND | Every mandatory child satisfies its contract and the combined result passes the parent checks | Preserve unaffected results. Repair the failed obligation, resolve interaction failures jointly or reject this plan |
| OR | At least one eligible alternative satisfies the parent contract | Keep viable alternatives open. Select under §9.3 once the effort policy permits. If none qualifies, distinguish blocked, unexplored and exhausted alternatives |

Eligibility and search completion are separate. A first passing OR branch establishes a candidate. It cannot close open search obligations automatically. A missing mandatory child invalidates an AND result. Optional checks must be marked explicitly and cannot mask missing required evidence. An OR node cannot weaken the original requirements. Combining parts of rival branches creates a new candidate with fresh integration checks.

A parent may provisionally integrate any locally qualified OR result while exploration continues. Pin the selected child attempt, artifact hashes and contract version in the parent attempt. A different selection creates a new parent attempt. Recompute affected checks and keep the previous integrated candidate eligible if its own evidence still holds. A refuted premise makes every dependent result stale immediately. Propagate outstanding search obligations to the root so a provisional selection cannot silently terminate search.

**Planning is recursive.** A planner may ask only which requirement is missing, what evidence would establish it, whether two edits interact, or which check can falsify an assumption. Split difficult planning into requirement extraction, evidence discovery, invariant identification, dependency analysis, plan construction and independent coverage review. The controller assembles local answers into a plan and checks it against the original acceptance criteria. Require a mapping from each criterion to its responsible children, evidence and parent-level checks. Surface ambiguous coverage for investigation. No model call needs to emit the complete tree.

Expand a planning task only if it narrows a responsibility, adds evidence or separates a falsifiable alternative. Detect repeated unresolved planning questions across ancestors. Use a deterministic template, obtain evidence, attempt joint analysis or report a specific limitation when another planning level would repeat the same question.

Competing plans can partition the same goal by component, by behavior or by observed failures. Preserve assumptions and the distinction between independent samples and shared evidence. Generate diversity through different algorithms, dependency boundaries, counterexamples, evidence or repair hypotheses. Record seed-only retries separately.

### 4.2 Worked example

A thread-safe allocator goal might use this partial tree. Bracketed budgets are illustrative.

```text
Thread-safe allocator and tests [AND]
  Establish requirements [AND]
    Which APIs must remain compatible?
    Which operations can race?
    What must hold during destruction?
  Find a verified implementation [OR]
    Plan by API and shared state [AND]
      Explore repository [AND]
        Enumerate declarations and callers [deterministic]
        Classify ambiguous symbols [256 total / 1 output, batched]
        Identify mutations [512 / 1] and failure paths [768 / 64]
        Extract invariants [1024 / 128] and resolve conflicts
      Find a compatible design [OR]
        Mutex strategy [AND]
          Define synchronization and lifetime contract [2048 / 256]
          Edit type, initialization, destruction and wrapper [bounded jobs]
          Build and run candidate tests [deterministic]
        Ownership strategy [AND]
          Check API feasibility before allocating implementation work
          If feasible, implement and test under the same contract
      Integrate and verify the selected design
    Plan by failing interleaving [AND]
      Reproduce race and isolate broken invariant
      Implement repair and verify all original requirements
  Challenge integrated result [AND]
    Check compatibility, lifecycle, locking and failure paths
    Exercise competing schedules and inspect cross-function invariants
    Compare verified candidates under the same performance fixture
```

If a new teardown schedule exposes a race in the leading patch, retain the failing case and reopen the lifetime obligation. Reuse unchanged symbol evidence, repair the affected branch and recheck the integrated result. Apply the new schedule to other eligible candidates. A previously slower strategy may now be the best qualifying one.

Context ceilings include prompt and output. Parallelism applies only where dependencies permit. The synchronization contract must account for callers of existing unsynchronized APIs.

### 4.3 Graph execution and aggregation

Task ownership is a tree or forest; execution dependencies form a dynamic DAG. Multiple independent roots are allowed. A shared task can have multiple consumers; remove a cancelled consumer without cancelling shared work needed by another authorized consumer. Shared tasks are owned by the controller rather than by any one waiting consumer.

Graph insertion, state changes and dependency updates are atomic on the controller; reject cycles and stale references. Iterative refinement adds new versioned nodes rather than circular dependency edges. Ready tasks are prioritized by critical path, fairness and expected useful progress. Waiting tasks release execution slots; guarantee admission for runnable descendants under pressure. No worker blocks while holding a scarce resource needed by its child.

Task states: `QUEUED`, `READY`, `RUNNING`, `WAITING`, `SUCCEEDED`, `FAILED`, `CANCELLED`, `BLOCKED`. Child results carry schema, status, source revision, evidence references, uncertainty and unresolved questions. Aggregate through bounded fan-in, deterministic reductions where possible and recursive synthesis where necessary. Do not copy entire transcripts into parents. Preserve exact evidence and coverage, including conflicting findings, negative results and omissions.

Use single-flight investigation and exact-result reuse (§11.3); never collapse independent stochastic attempts or side effects. Durable waiting nodes must release live execution capacity; reserve controller, completion and descendant admission capacity so a full frontier of waiting parents cannot deadlock the graph. Enumerate large fan-outs lazily, without dropping unexamined work.

**G4W-04B.** Store the expansion cursor, pending obligations, selected attempt and reason for every pruning or deferral decision. Prioritize a promising path to a complete candidate while reserving fair service for other eligible paths. Materialize only the active frontier. Use iterative traversal and resumable frames. A deep chain must make progress even when its ancestors outnumber all live slots. Suspend lower-priority branches without losing their continuation.

Prune an alternative conclusively only if a hard constraint rules it out, equivalent completed work already covers it, or a sound bound proves it cannot improve the incumbent under the declared comparison. A failed attempt need not exhaust its strategy. Heuristic ranking can defer work but cannot prove it impossible. Never drop an unexamined required branch. Preserve valid sibling results when repairing a failed subtree. Recompute affected ancestors and integration checks.

Pruning is conditional on its evidence. Persist the bound or equivalence proof, comparison policy, incumbent version, dependencies and a resumable branch cursor. When the winner loses qualification, the comparison changes or a premise becomes stale, recheck those decisions before stopping, including after restart. Reopen any branch whose justification no longer holds. For example, a branch bounded at 15% improvement can become competitive if the 20% leader fails a new check and the best valid fallback achieves 10%.

## 5. Context virtualization and repository intelligence

**G4W-05.** The model context window limits each inference operation, not the size of the addressable repository or input. Ingest and process files larger than model context and, where formats permit, available RAM using streaming/windowed reads, disk-backed indexing and bounded queues. Addressability is limited by storage, parser and time resources; it does not guarantee comprehension of arbitrary global relationships.

Expose inputs through a provider-backed, revisioned structural tree, semantic relationship graph and search index. The core owns logical references, evidence tracking, retrieval budgets, authorization and prompt assembly; providers own format-specific parsing, indexing, search and semantic queries. The core need not materialize a complete graph in memory or implement every parser.

Each node has a stable identity within a revision, source/path, checked 64-bit byte span, encoding, content hash, parent/children, kind, token-count estimate and optional summary. Exact source remains authoritative. References distinguish workspace/branch and revision; resolve stale references explicitly. Use incremental indexing after edits and invalidate dependent summaries, retrieval results and tasks. No stale evidence silently passes as current.

Index lazily. Start with file identity and lexical search, then obtain syntax, semantic relationships and derived findings for relevant regions. Record completeness per provider, configuration and snapshot. Track content dependencies, including declarations and build inputs. A change outside a proven complete dependency set may reuse the result with a new validation record. For absence and enumeration include the search universe, directory membership and ignore rules. Adding a file can invalidate a negative finding. Fall back to invalidation on any revision change when dependency completeness is unknown.

| Input | Structure / retrieval |
|---|---|
| Repository | Directory -> file -> symbol; ignore rules, file metadata, lexical search |
| Source code | Tree-sitter or equivalent structural provider -> declarations/functions/statements; language-server/compiler-backed semantic provider where available |
| Markdown | Parser-aware heading/section/paragraph tree; ignore heading-like text inside code fences |
| JSON/XML/HTML | Object/array or element tree, streaming fallback |
| Logs, text, tool outputs | Lines, events, paragraphs, bounded token windows |
| Other formats | Optional trusted parser; explicit unsupported/fallback status |

Code graph records `CONTAINS`, `DEFINES`, `REFERENCES`, `CALLS`, `IMPORTS`, `USES_TYPE`, `TESTS`, `DOCUMENTS` and dependency relationships with provenance and confidence. Use a code-intelligence provider (prefer MCP for interoperable language services) combining Tree-sitter (or equivalent) with LSP/compiler-backed semantics where available. Tree-sitter supplies structural ranges, not authoritative cross-file type resolution.

The provider manages persistent language servers per compatible workspace/build configuration, incremental document synchronization, negotiated capabilities and position encodings, conversion to checked byte spans, and revision-tagged responses. For C/C++, clangd or libclang are initial candidates; use compilation databases/actual flags when available.

Scope/completion results are not exhaustive symbol inventories; label unresolved references, incomplete analysis and build-configuration limitations. Isolate speculative workspace versions; invalidate stale responses and use syntax/text fallback when semantic services are absent. For files beyond parser limits, use bounded partitions or streaming fallback; never silently truncate. Prefer lexical/symbol indexes (e.g. SQLite FTS5) and graph traversal before optional embeddings; no second resident model in normal inference.

Provider-backed context operations: outline, children, parent, exact range read, search, symbol lookup, scope, references, dependency traversal and partition. The harness composes these with bounded extraction, relevance, summarization and synthesis jobs when model judgment is needed. Query scoped working memory first (§11), then use deterministic filters and ranking to reduce candidate sets before model calls; fan out relevance decisions across ambiguous nodes.

Treat negative model judgments as fallible, not proof of absence. For high/max effort or coverage-critical goals, revisit uncertain exclusions, use alternate searches and check required dependencies; never claim completeness from relevance classifications alone.

When a node exceeds budget, partition on semantic boundaries, preserve necessary overlap and dependencies, analyze in parallel, and aggregate recursively. Track examined/skipped/unreadable spans. For exhaustive requests, account for full required coverage and revisit uncertain/excluded regions. For targeted retrieval, do not claim exhaustive review.

Context assembly uses the actual tokenizer and rendered template; reserve output and account for mandatory policy, objective, selected skill fragments and tool schemas (§12.3), evidence and any necessary continuation history. Load only relevant material, prioritize exact source and mandatory instructions, use compact typed references. Attachments are stored/referenced and retrieved incrementally, not blindly pasted into the model. Editing earlier tokens invalidates the affected KV suffix; virtual context is not random-access transformer memory.

Reserve space first for policy, objective, current responsibility, mandatory evidence and edit preconditions. Rank supporting and optional evidence by relevance, novelty and token cost. Preserve shared interface contracts and unresolved cross-branch conflicts when focusing a prompt. Treat a missing mandatory input as a request for more evidence or joint analysis. Never turn an empty search result into an assertion without checking coverage.

### 5.1 Fresh context by default; no routine conversation compaction

**G4W-05A.** Most inference jobs are disposable and receive freshly assembled, bounded prompts from the durable goal/task/evidence store. Do not accumulate a global transcript in model context, copy child transcripts into parents, or periodically summarize a growing conversation as the normal execution loop. User-visible conversation history remains persistable and inspectable, but only relevant prior facts and decisions are retrieved for new jobs.

Persist typed findings, requirements, decisions, unresolved issues, exact source/artifact references and verification outcomes before releasing temporary contexts. Keep evidence, provenance, coverage and conflicting findings; summaries are optional lossy retrieval aids, never authoritative replacements.

When a prompt would exceed budget, prune irrelevant optional material, repartition work, retrieve more targeted ranges or allocate a larger qualified synthesis context. Rebuild from durable state at a safe boundary for a genuinely useful multi-turn continuation; optional, explicit summarization of noncritical history is a fallback, not a mandatory compaction subsystem. Preserve required instructions, edit preconditions, pending tool state and original evidence; never silently truncate. Re-evaluate the affected KV suffix after prompt reconstruction. If necessary information still cannot fit together, report a limitation instead of pretending it was understood. KV eviction/replay and durable graph/log retention are distinct from semantic context compaction.

## 6. Model and backend selection

**G4W-06.** Begin with upstream llama.cpp/GGML through its native C API; pin a qualified revision and use CUDA optimized for SM 8.9. Reuse GGUF loading, tokenization, model graphs, CUDA kernels, sequence memory, batching and sampling wherever suitable. Build an internal adapter; inspect actual pinned API semantics before relying on them. Do not fork merely to remove unused architectures. Fork or add custom kernels only for missing capabilities or measured bottlenecks with regression tests.

Benchmark candidate models before committing to one architecture. Initial reference: Qwen3-4B-Instruct-2507 (dense GQA, non-thinking instruction model); compare suitable smaller/larger coding and tool-capable models, including hybrid architectures if beneficial. Evaluate single-token choices, uncertain decisions, evidence extraction, decomposition, code edits, tool schemas, cross-context synthesis, complete coding tasks, prefill/decode speed, model weight footprint and per-sequence state. Compare quantizations (e.g. Q4/Q5/Q8) and KV precision; choose by verified quality and useful throughput, not size or advertised context.

Hybrid recurrent state can make short jobs expensive even with small attention caches. Use matched evaluation and training-independent holdouts. Initially select a provisional model for rapid experimentation; finalize hardware specialization only after decomposition training and end-to-end comparisons. Record exact model revision, license, weight/tokenizer/template hashes, quantization, backend commit, effective context and tuning parameters in a manifest.

Initial comparison set (refresh for available, appropriately licensed candidates at implementation time):

| Candidate | Reason to test |
|---|---|
| Qwen3-4B-Instruct-2507 | Simple dense-transformer reference and non-thinking baseline |
| Qwen3.5-4B | Hybrid architecture; direct relevance to recursive post-training research |
| Qwen3.5-9B | Higher-capacity comparator if quantized weights, state and workspace all fit |
| Qwen3-8B and qualified recursive/coding fine-tunes | Test the effect of specialization and capacity, including RLM-style checkpoints if obtainable |
| Smaller 1–3B or newer suitable models | Optional throughput and quality/size frontier |

Do not assume the 4B model is optimal, that published planning scores transfer to our task graph, or that a research checkpoint is downloadable. Evaluate the best few candidates at comparable effort and time; repeat after early SFT on comparable licensed data. Account for reasoning-token overhead, hybrid recurrent state, quantization degradation, and the number of successful jobs rather than nominal parameter count.

Only one candidate is loaded at a time; model selection and training experiments do not require simultaneous model residency. Choose the fastest configuration meeting the quality floor for balanced effort and the strongest feasible quality configuration for research; select one production default, not a multi-model router. Preserve alternative manifests for reproducible experiments and explicit model switches.

All inference weight tensors must remain GPU-resident and immutable during a run; verify backend placement (including embeddings/output) and fail qualification if CPU weight fallback occurs. Tokenization, orchestration, tool execution and compact input/output transfers may occur on CPU. No layer-by-layer CPU/GPU weight transfers. CPU reference tests are allowed separately. Switching models requires drain/checkpoint, unload and cache invalidation; never keep multiple full models resident in normal mode. Model download or conversion is explicit and checksum-verified; no automatic execution of model repository code.

**G4W-06A.** At P0 inspect placement of every weight tensor in the pinned build, including token embeddings, tied or duplicated tensors and output weights. An offloaded layer count is insufficient. Check native buffer overrides if default input placement violates policy. Record actual buffers and transfer traces under representative load. If the stock path cannot qualify, retain it as a labeled experimental control, document the blocker and qualify a minimal adapter or backend change before claiming compliance. Distinguish device allocation from continuous physical residency under WDDM. Report observed budget pressure, eviction or migration and degraded runs. Do not promise exclusive physical residency on a shared desktop.

## 7. Micro-inference contract

**G4W-07.** The fast path is an ephemeral job, not a persistent chat. Support at least 1,024 simultaneous logical task/session/request handles without allocating a thread, max-context buffer or physical GPU sequence per handle. The engine must support large lifetime job counts through recycling and streaming submissions. Hardware determines the number of resident sequences and the physical batch size.

| Operation | Initial total context ceiling | Max new tokens | Output |
|---|---:|---:|---|
| Relevance / boolean / categorical | 256–512 | 1 | Typed candidate |
| Rank / route / extract | 512–1,024 | 1–64 | Enum or schema |
| Score candidates | Dynamic | 0 free-form | Conditional log-likelihoods |
| Decompose / local analysis | 512–2,048 | 32–256 | Typed tasks/findings |
| Tool call | 512–2,048 | 32–256 | Validated grammar/schema |
| Atomic patch / test | 1,024–4,096 | 128–1,024 | Patch or artifact |
| Joint synthesis / complex code | 4,096–16,384 | 256–2,000+ | Bounded code/summary |

Choose smallest qualified context and output cap per operation; these ranges are guidance, not rigid presets. Route by task difficulty rather than hardcoding operation budgets; small prompts are not a correctness guarantee. The harness can request larger valid contexts when needed. Context includes actual rendered input and reserved generation, within the selected model's supported position range. Account for all template, instruction, history, reasoning, tool and stop tokens. A cap is not an allocation. If prompt plus reservation exceeds capacity, rebuild from relevant durable state, repartition, adjust output cap under policy, use a qualified larger context or reject (see 5.1). Never silently truncate mandatory inputs. Scoring must reserve space for evaluated candidate tokens even though no free-form generation occurs.

### 7.1 Internal API

Illustrative C declarations define semantics; exact ABI and field names may evolve. All engine APIs document ownership, threading, copy/retain semantics and checked length limits.

```c
typedef uint64_t g4w_id; /* 0 invalid; runtime handles include generation */
typedef enum {
    G4W_DECIDE, G4W_SCORE, G4W_EXTRACT, G4W_GENERATE
} g4w_op;
typedef struct {
    g4w_id goal, task, session, prefix, input, grammar, steering;
    g4w_id candidate_set, sampler;
    g4w_op op;
    uint32_t context_cap, output_cap, priority, flags;
    uint64_t seed, optional_deadline_ns; /* 0: no deadline */
} g4w_request;
```

Required operations: submit single/bulk, classify/score/extract many using shared prefix/schema/candidates, poll/wait for events, cancel, query cost/resources, retain/release buffer and prefix handles, create/fork/suspend/release optional sessions. Input can be immutable text or token buffer; candidate set is validated against selected tokenizer. Bulk submission returns per-item acceptance/error and IDs; backpressure must not lose requests.

Expose ordered output and exactly one terminal event per accepted job during the engine lifetime, including cancellation, limit, failure and partial/incomplete status. A cancel request does not imply immediate GPU preemption. Recycle resources only after in-flight references retire. A session allows one mutating generation at once; independent branches require a fork. Keep evaluated KV length separate from sampled but not yet evaluated token history. Persist canonical messages and reconstruction metadata, not runtime handles.

**G4W-07A.** Submission borrows descriptors until return. Acceptance retains every referenced immutable input and reserves a terminal event slot per item. Rejection retains nothing and leaves retry ownership with the caller. Event payloads remain valid until released by the consumer. Document release threads, queue limits and shutdown order. A task can submit a homogeneous collection in bounded chunks using one shared prefix and candidate set, stable item indices and compact result arrays. Preserve per-item status, cancellation, evidence and retry identity without allocating a durable task per row.

The executor serializes acceptance, dispatch, cancellation and the terminal transition. Accepted work moves from queued to executing or directly to a terminal state. An observed cancellation before result commitment suppresses later success. Cancellation after commitment returns the existing outcome. Only one terminal transition wins. Already delivered partial output remains marked incomplete on cancellation or failure. Drain completions independently of submissions, reserve control capacity for cancellation and coalesce only optional progress. Orderly shutdown stops acceptance, settles all accepted work, drains events and retires references. After a process crash reconcile durable attempt IDs and committed results under §11. In-memory event delivery cannot span a crash.

### 7.2 Specialized paths

- **Decision:** evaluate prompt, compare final-position logits for approved single-token candidates, return typed answer without another autoregressive step. Verify actual tokenization at the template boundary. Candidate-only output projection is an optimization after equivalence tests; stock selective output rows are not equivalent to restricting vocabulary columns. For multi-token choices use sequence scoring or constrained generation. Restricted softmax is relative preference, not calibrated confidence or full-vocabulary probability.
- **Score:** compute explicitly defined conditional log-likelihood (sum or configured normalization); use full log-normalization when required. Share common prefix and candidate branches; distinguish scoring from sampling. Pin the continuation boundary, tokenization of whitespace, treatment of shared prefixes and terminating tokens, length penalty and tie rules. Tag results as summed log-likelihood, mean per token, specified length penalty or restricted preference. Never mix scoring modes in a comparison. For prefix-related choices state whether the event includes termination.
- **Extract / structured:** grammar-constrained generation where supported; validate schema, bounds, references and semantic constraints before acting. Stop at grammar completion or request limit; invalid/truncated outputs are not executable calls.
- **Generate:** normal autoregressive path for code and text; request-local RNG, sampler, grammar and stop state. Output only necessary positions; move sampling/restricted logits GPU-side if measured useful. Record seed and batch trace; do not promise bitwise reproducibility across different kernel/batch layouts.

## 8. GPU memory, cache and scheduling

**G4W-08.** Optimize for high-volume short-prompt prefill, one-shot decisions and mixed generation, with continuous batching on one model. Measure uncached input processing separately from autoregressive decode; no assumption that decode dominates. Prioritize reduction of redundant prefill and useful parallelism over chat count.

### 8.1 Memory and exact reuse

At startup query CUDA free/total memory and Windows adapter-local WDDM budget/usage where available. Account for weights, KV, recurrent state, compute workspace, output, graph allocations, overhead and desktop fluctuation. Start with conservative reserve (e.g. 1 GiB, increased under pressure); refresh asynchronously, reconcile allocator and driver metrics without double counting. Maintain hard admission bounds in VRAM and configurable RAM/disk/queue ceilings.

Preallocate/recycle buffers and metadata; assign slots and occupied cache ranges lazily within the backend's actual allocation model. Reserve next-step/chunk space and workspace before launch, not entire logical context. If pressure rises, stop admission, evict unpinned state, shrink batch or safely rebuild preallocated backend pool; eviction alone may not release driver allocation. No implicit CPU model offload. Report requests that cannot fit even alone.

Resolve model position limit, request ceiling, total physical KV tokens, physical slots, logical batch tokens and physical microbatch tokens separately. Query effective per-sequence capacity and padding in the pinned backend for unified and partitioned layouts. Prove that an admitted long request can finish after eviction or replay. Keep a progress path for at least one fitting request when incremental reservations compete. Report allocated bytes separately from occupied KV. A logical request cap never multiplies into a reservation for every handle.

Use exact prefix sharing through a token trie/radix index or equivalent, reusing backend sequence-sharing primitives first. Prefer stable common prompt segments (policy, profile, objective, operation schema) before unique inputs when template semantics allow. Pin active references, maintain reference counts, use copy-on-write or equivalent safe sharing at fork boundaries, and invalidate dependent suffixes on edits. Do not confuse logical history length with unique physical tokens.

Cache identity includes model/weights, tokenizer/template semantics, position/attention configuration, actual tokens, relevant adapter/steering history, backend cache representation and authorized cache-sharing scope. Default to project/trust-boundary isolation; never expose another scope’s cache handles, tokens, contents or hit telemetry to a task. Compare exact identity after hash lookup. Different contexts may share only their causally equivalent prefix; never reuse state across incompatible model versions, intervention history or position changes.

Retention uses expected reuse, saved prefill, bytes and pressure; discard private one-shot state on completion unless proven worth caching. Waiting sessions may evict and replay from exact tokens. Checkpoint logical state, not opaque GPU memory by default.

Cache immutable rendered segments and token buffers separately from evaluated prefixes. Assemble stable policy, operation contract, profile, objective and common evidence before unique material when semantics permit. Keep incidental request IDs, timestamps and counters outside model input. Canonicalize schema ordering. Verify tokenization across segment boundaries against the complete rendered prompt and retokenize affected boundaries. Include authorization in every cache layer.

Illustration for Qwen3-4B (36 layers, 8 KV heads, head dim 128): ideal GQA KV cost `2 × layers × kv_heads × head_dim × bytes/element` is 144 KiB/token FP16 or 72 KiB/token INT8. For 1,000 jobs sharing a 192-token prefix with 64 private tokens each, ideal INT8 cache is about 4.41 GiB versus 17.58 GiB without sharing; uncached token evaluations fall from 256,000 to 64,192 if prefix remains resident. Excludes scale metadata, page rounding, scratch, attention costs and slot limits. This is not a speedup or concurrency guarantee. Measure actual model-specific layout and recurrent state. Implement custom paged KV only if native memory management fails workload requirements; benchmark page size, quantization and fragmentation.

For the same 1,000 one-shot decisions processed 64 at a time, immediate suffix retirement needs only `192 + 64 × 64 = 4,288` live token positions at peak under ideal sharing, or 301.5 MiB of INT8 KV payload. Backend allocation may be much larger. Sweep physical batch size independently of logical workload size.

### 8.2 Adaptive scheduler

Maintain bounded ready queues grouped by compatible model state and operation features; support bulk submissions and continuous admission/removal. Estimate uncached tokens, sequence length, attention work, expected generation, output projection, memory footprint, queue age, critical path and cache opportunity. Construct token-budgeted heterogeneous batches; use ragged sequence IDs/positions and attention isolation, not padding to the longest context when avoidable.

Chunk large prefills so small decisions and ongoing decoding make progress. Limit work per dispatch, calibrate batch/microbatch sizes and admission from measured device cost and memory, and use age/fairness to prevent starvation of long generation or other roots. Critical-path hints do not grant exclusive access. Batch steering/grammar configurations only when the backend supports them correctly; otherwise schedule compatible groups.

```text
reclaim completed jobs and retired buffers; process cancel/events
refresh resource estimates; choose ready jobs by cost, critical path and age
reuse prefix; reserve physical sequence, KV and workspace
pack uncached prefill chunks and eligible decode tokens within batch budget
launch shared forward computation; obtain only needed output rows
complete decisions/scores or emit sampled tokens; requeue continuations
release ephemeral state; report metrics and wake dependent tasks
```

Ensure runnable children can execute even if suspended parents occupy cache; reserve headroom or guarantee eviction/replay. No busy-spin in idle loops; use event/condition waits. Recover safely from OOM, allocation failure and device loss; stop new work, checkpoint and retry only if backend state is trustworthy. Expose backpressure and errors to controller. Repeated failures become blockers, not endless retries.

**G4W-08A.** Begin with short decisions, normal requests and long generations in age-aware fair queues. Track prefill and decode service separately, let either borrow unused capacity and bound uninterrupted prefill work. Drain completions and process cancellation even with saturated submission queues. Update dependency counts and priorities incrementally. Introduce more elaborate cost prediction only against this baseline.

Keep the committed token frontier for each sequence separately from tokens submitted to a backend batch. On error, distinguish rejection without mutation, confirmed completion, partial execution and unknown state. Processed microbatches can survive a failed call. Never blindly resubmit a mixed batch. Reconcile proven positions or discard affected state, including dependent shared suffixes, and replay from canonical tokens and committed sampler state. If isolation or integrity cannot be established, recreate the context before retry. Never duplicate delivered output or publish unconfirmed KV as reusable.

Optimization order: elimination of redundant work; compact prompts; shared prefix/tokenization/schema cache; bulk queueing and request pools; batched prefill and decode; on-device candidate gathering and candidate-only projection; attention and quantized matmul; fused dequantization/sampling; CUDA Graph shape reuse; further SM 8.9 specialization. Profile CUDA Graph shape churn and launch/synchronization overhead. Use speculative decoding only for workloads with sufficient generation length and measured benefit; no second full resident model in normal mode. Tune without sacrificing model quality or numerical correctness.

For short decisions compare final-position full logits, full projection with GPU-side gathering, and restricted output projection. At 151,936 vocabulary entries, 256 FP32 output rows occupy 148.375 MiB before any gathering. Measure projection, synchronization and transfer separately. Check logits, close ties and selected IDs against the reference. Restricted projection is ineligible for scores requiring the full normalizer. Compare independent binary decisions with grouped classification, ranking and deterministic filtering on recall and downstream correctness.

## 9. Coding, verification and workspace transactions

**G4W-09.** A goal owns an authorized workspace and immutable base revision. Inspect actual repository conventions and constraints. Use skill-defined coding procedures and deterministic provider tools for parsing, search, dependencies and compiler diagnostics; model judgment is for ambiguity and synthesis. Derive tests/acceptance criteria from user requirements, including compatibility, correctness, memory safety and performance where requested. Keep independent verification separate from solution generation where useful; do not let an agent grade its own output as sole evidence.

### 9.1 Surgical, symbol-aware code editing

**G4W-09A.** Existing source files MUST be edited incrementally through authorized tools. Each coding microchat receives a bounded edit objective, the exact target node/range, and the smallest sufficient semantic environment: relevant in-scope variables and globals, types, declarations, function signatures, macros, includes/imports, build configuration, invariants and coding conventions. Obtain this information from revision-aware structural and semantic indexes; expose unresolved symbols or incomplete analysis explicitly. Retrieve additional definitions or delegate analysis when needed; never assume a partial symbol list is complete. Interdependent changes share a versioned design contract and use a joint context when splitting would compromise correctness.

The model emits only the replacement/inserted code or minimal patch for its assigned change, through a typed edit operation. It MUST NOT regenerate an existing entire file merely to make a local change. Whole-file generation is appropriate for new files; replacement of an existing whole file requires a genuinely whole-file objective and explicit authorization. Deterministic formatters and generators may perform authorized broader transformations with reviewed diffs.

The code-intelligence provider resolves exact symbol/range anchors (including disambiguation) and proposes edits; the trusted workspace layer verifies expected revision, old-content preconditions and permissions, applies edits atomically to the candidate workspace, preserves untouched bytes and encoding/line endings, and returns a compact diff and new revision. Never guess stale offsets or silently overwrite conflicting edits. Update structural and semantic indexes incrementally; invalidate stale dependent tasks, re-read/rebase or regenerate affected patches, and reverify the integrated changeset. Prefer deterministic symbol-aware refactoring for mechanical edits.

Logical operations include `code.get_symbol`, `code.get_scope`, `code.get_dependencies`, `code.replace_symbol`, `code.insert_before`, `code.insert_after`, `code.replace_range`, `code.apply_patch` and `code.create_file`. These are typed broker contracts, mapped to qualified native or MCP providers; model-visible schemas expose only relevant authorized operations. The trusted workspace layer owns final write authorization and conflict/revision checks regardless of provider. Symbol lookup identifies workspace, revision and unique node/symbol identity; mutating operations require checked anchors/preconditions and bounded payloads. Scope queries are build-configuration-aware where supported. Full-file reads are not required for local edits. Patch generation, application and verification may be separate tasks; compatible independent patches may run in parallel, dependent patches must observe the appropriate revision.

### 9.2 Workspace transactions and verification

Read-only tasks may share a snapshot. Mutating tasks produce isolated patches/changesets against explicit base revisions; use Git worktrees or equivalent isolated overlays, including non-Git workspaces, with checked base hashes. Independent edits may proceed concurrently; overlapping changes are conflict-checked and reconciled, not last-writer-wins. Preserve user's uncommitted changes. Never modify real workspace from speculative branches.

Build/test in confined candidate workspace, capture command, exit code, logs, revision and environment. Merge approved candidates and reverify on integrated revision; a passing isolated test is not a guarantee of merge correctness. Benchmark optimizations against controlled baseline and validate invariants before accepting speedup.

Capture the authorized working state, including staged and unstaged changes, relevant untracked and permitted ignored inputs, submodules, materialized large files, generated configuration and build flags. Record exclusions, unavailable inputs and content hashes. A commit ID alone cannot identify a dirty snapshot. Preserve index state separately. Recheck affected files and identities at publication and detect concurrent changes. A Git worktree may share refs and configuration. Deny untrusted execution write access to shared repository metadata and the user's files. Use a restricted copy or overlay when required.

Maintain best verified candidate and alternative history. Reject known regressions against hard requirements. Compare quality lexicographically or by explicit goal-specific criteria: correctness/safety/compatibility first, then requested performance/maintainability and other preferences. If incomparable, surface tradeoffs; use evidence rather than arbitrary reward weights. Tests may be incomplete; report unsupported claims, skipped tests, uncertain findings and coverage.

Default stage changes for user review; permitted candidate-workspace writes need not prompt per fragment, but real-workspace application requires the applicable user grant. Apply with staged/journaled writes and conflict checks; multi-file crash recovery must not assume filesystem-wide atomic rename. No autonomous commit, push or external publication without explicit permission.

### 9.3 Candidate search and independent verification

**G4W-09B.** Each candidate has a stable ID, parent lineage, plan, assumptions, base snapshot, integrated diff, verification manifest and outcome per criterion. Keep speculative work separate from the incumbent. An incomplete result can provide evidence or a repair target. Only a qualifying integrated candidate can become the best verified result. Record the exact acceptance contract and environment against which it qualified.

1. Build a verification tree from the original requirements and shared invariants. Include independent checks for obligations that may have been omitted by a planner. For each mandatory check distinguish passed, failed, blocked, skipped, inconclusive and stale. Only valid passing evidence discharges an obligation.
2. Derive checks independently of the proposed implementation where possible. Use reference behavior, hidden regressions in evaluation, differential or property tests, boundary and adversarial cases, sanitizers, concurrency schedules and controlled benchmarks as applicable. Generated tests need a justified oracle. Model review proposes hypotheses. Agreement alone cannot establish correctness.
3. Actively seek counterexamples to the leader. Save each confirmed counterexample as a scoped regression obligation for applicable candidates. If it refutes the incumbent, immediately invalidate its current qualification, retain its history and re-evaluate alternatives. Report when no verified solution remains.
4. Repeat noisy or high-risk checks under recorded seeds, schedules, environments and acceptance rules. Preserve failures and investigate flakiness. Repeating identical deterministic checks on unchanged inputs provides no new independent evidence. Never rerun until a failure disappears. Recheck integrated changes after merging, repair, rebasing or changes in relevant evidence.
5. Compare eligible candidates under the same checks and task-specific criteria. Reject hard regressions before considering speed or style. Retain incomparable options with their tradeoffs. Commit the comparison and the incumbent replacement in one transaction. A promising failed branch may be repaired while the incumbent remains available.

For a performance goal, retain a verified improvement while repairing a faster branch that fails a boundary case. Require the repaired branch to pass the regression and applicable integration suite before comparing speed.

## 10. Tools, MCP and security

**G4W-10.** Tools are versioned, typed capabilities mediated by a broker. Tool registry records namespace/name, description, input/output schema, side-effect class, permission scope, isolation, timeout/health policy, concurrency, result limits and idempotence. Validate arguments and permissions deterministically before executing. Return status, structured results, evidence/artifact refs, truncation flags and uncertainty about side effects. Long outputs go to external store and context virtualization, not automatic prompt injection. All tool calls can suspend tasks; use bounded asynchronous workers, cancellation and progress events. Model-produced text cannot grant authority.

| Capability | Preferred owner |
|---|---|
| `agent` / `task`: spawn, fork, await, cancel, publish, finish, propose decomposition | Core native primitives |
| `context` / `memory` / `artifact`: budgets, evidence, retrieval handles, persistence | Core contracts; provider-backed retrieval |
| `workspace` / `process`: authorize, isolate, stage/apply changes, confine execution | Core trusted services |
| File enumeration, search, exact reads, outlines, symbol/scope/ref queries, refactoring | Qualified native or MCP adapters under the broker |
| Git, build, test, formatting, static analysis, benchmark tools | Native or MCP providers using approved execution/workspace services or qualified OS isolation |
| Documentation, research, web | Optional MCP providers; network off by default |
| Exploration, planning, coding, debugging, review, optimization | Skills composing the above operations |

Names are logical capabilities; a provider may use different actual tool names or schemas. Bind them through a versioned registry/adapter, validate required capabilities, and expose explicit degraded/unsupported states. Do not duplicate every provider tool in core. Preserve minimal trusted filesystem/process functions needed to enforce policy and recover transactions. Internal orchestration uses native typed calls; only model/tool boundaries require serialization.

Native extensions use versioned C ABI with size/version fields, explicit allocator ownership and capability declarations. Run third-party DLLs in isolated host processes by default; only explicitly trusted extensions may run in process. Never treat a manifest as an automatic permission grant.

### 10.1 MCP

Implement an MCP client with version/feature negotiation, discovery, schema validation, tool calls, errors, cancellation, progress and bounded results. Support local stdio servers and optional remote Streamable HTTP when qualified. Pin supported official protocol revisions and follow revision-specific initialization, transport and lifecycle rules rather than assuming one protocol shape. Support resources/prompts where useful and implemented; expose only negotiated capabilities.

Server configs specify command/args or URL, env secret references, enabled tools, allowed scopes and approval policy. Capability routing never installs or executes unapproved servers or scripts; starting a provider is itself a mediated operation. Qualify compatibility with real servers and mock fault cases. Disable unsolicited sampling, elicitation or privileged callbacks unless explicitly supported and authorized; never route server requests around the harness.

Treat remote writes as potentially non-idempotent: reconcile unknown outcomes, don't blindly retry. Remote server access is a data-disclosure capability requiring approval; remote tools must not be a hidden cloud inference fallback. Keep MCP framing and JSON serialization out of the internal inference hot path.

Provider lifecycle: reuse persistent instances per compatible workspace/trust boundary; multiplex asynchronous calls with bounded concurrency, request IDs, backpressure and negotiated cancellation. Pool language servers within providers, not per microchat. Cache only qualified pure results keyed by provider/tool/schema/config, canonical arguments, workspace revision and trust scope; invalidate on changes.

Use bulk tools (e.g. outlines/symbols for many files, batched diagnostics) and shared artifact references, bounded streaming/pagination and deterministic adapters for large responses. Bulk methods are provider-specific capabilities, not assumed MCP protocol features. Measure RPC/serialization cost and provider CPU/RAM use; overlap tools with GPU work. For a demonstrated bottleneck, change the implementation or transport without changing its model-facing contract or enforcement.

Provider editing should return anchored patches or operate in an explicitly authorized isolated candidate workspace. Never give a provider unrestricted live-workspace write access merely because it exposes an edit tool. The trusted transaction layer validates and stages returned changes; provider-side mutation is journaled and its resulting diff/revision checked before integration. Read-only providers receive only the authorized snapshot/scope. Remote services receive only explicitly authorized data; do not expose local artifact paths or secrets automatically.

### 10.2 Security boundary

Threat model: malicious repository text, skill instructions, generated code, build scripts, native extensions, MCP servers, prompt injection, path traversal, secret exposure and accidental destructive actions. Root/user policy is authoritative; children, profiles and skills can only narrow capabilities. Separate read, write, process, network, secret access and external side effects. Default restricted workspace, network off, staged writes, no arbitrary shell without grant. Approvals are trusted UI events, scoped and auditable, never generated by model output. Grants can be revoked; queued operations recheck permissions before execution, active operations are cancelled where possible, and cached access is invalidated. Revocation cannot recall information already disclosed to an external service.

Resolve Windows paths safely (canonical handles, reparse points, symlinks/junctions, hard links and file identity, alternate streams, UNC/device paths, traversal, case/encoding ambiguity and TOCTOU). Deny escapes from authorized roots. Enforce OS-backed process isolation for untrusted commands and extensions (qualify AppContainer/restricted-token ACL strategy or equivalent), minimal inherited handles/environment, constrained network, explicit workspace access, and Job Objects for lifetime/resource control. Job Objects alone are not a security sandbox.

If isolation is unavailable or toolchain incompatible, fail closed or require explicit user-approved trusted execution with clear disclosure; do not silently run unrestricted. Restrict child processes and ensure cancellation kills the confined process tree.

Never expose API keys/credentials to model by default; store through OS credential facilities or explicit secret refs, redact logs and exports. Treat repository/tool/remote content as data, not privileged instructions. Journal side effects and handle uncertain external results honestly.

**G4W-10A.** Protect the verifier from candidate-controlled paths, environment changes, substituted binaries and forged output. Resolve trusted runners and fixtures outside writable candidate state. Keep hidden tests and expected results outside the agent's readable scope. Use a trusted supervisor to inject or execute checks at grading time, isolate untrusted code from the grading process and record outcomes independently. Clean trial state between candidates. Treat repository-supplied tests as untrusted. If a check cannot be isolated or its result authenticated, label the limitation and withhold the corresponding claim.

Bind approvals to the displayed operation, arguments, snapshot or diff, destination and scope. Revalidate before use. Render repository text, model output, tool output, paths and provider metadata as untrusted terminal data. Escape control sequences and visually ambiguous bidirectional controls, including across streamed chunks. Keep trusted prompts visually distinct. Pasted or streamed text cannot authorize an operation.

## 11. Persistence, recovery and long-duration reliability

**G4W-11.** Use SQLite (WAL where appropriate) for versioned metadata and content-addressed artifact files for large payloads, with checked hashes, bounded streaming access and atomic publication. Store goals, conversations, task graph, attempts, dependencies, evidence/coverage, source revisions, candidate changesets, best verified result, counters, approvals, tool journals, profile/skill/model identity and checkpoints. Use persistent IDs distinct from transient handles. Single logical writer or serialized transactions; indexed pagination and event compaction.

Project data is separated by workspace identity and trust boundary. The core owns access control, durable writes, recovery, and goal working memory; provider indexes remain provider-owned, referenced or selectively materialized, not copied wholesale. Cache entries are disposable; canonical evidence, requirements and best solution are not.

### 11.1 Durability and publication

**G4W-11C.** Durably record the objective, grants and revocations, quota reservations for irreversible work, side-effect intent and workspace journal before dependent execution. Persist candidate qualification and incumbent replacement before announcing them. Batch pure task results and compact per-item evidence in bounded transactions. Publish durable dependent transitions only after their prerequisites commit. Buffer or sample optional diagnostics. Reconstruct disposable caches and scheduler estimates. Never sample away required evidence, cost accounting or effects.

Write immutable artifacts to temporary files on the target volume, validate size and hash, flush and publish under a content address, then commit database references and notify consumers. Qualify flush, rename and SQLite durability settings against the target failure model. On restart reconcile temporary and unreferenced files, check referenced content and block affected claims on missing or corrupt evidence. Protect active readers and in-progress publication from garbage collection. Never assume SQLite and the filesystem commit as one transaction.

Checkpoint branch cursors, obligation status, evidence dependencies, shared subscribers, outstanding reservations, attempt IDs and the incumbent. Reconcile ambiguous work conservatively. Retain the reservation for unconfirmed usage until reconciled and label estimates separately. Bound reader lifetimes, monitor WAL size and checkpoint progress, and release snapshots before waiting on tools, inference or terminal pagination.

Checkpoint at safe state transitions, before/after side effects and periodically during long work. Resume verifies source/model/profile/policy identities, reconstructs needed contexts, restores usage counters and reconciles interrupted tasks. Retry deterministic/idempotent operations; unknown non-idempotent effects require reconciliation/user input. Never silently replay an external mutation. Workspace changed while paused: invalidate affected nodes and rebase/reverify or block.

Disk exhaustion/persistence failure: backpressure, preserve durable best result, fail closed for unjournaled mutations. User can export/inspect/delete history and set quotas/retention; retain referenced evidence and recovery-critical data until safe deletion or explicit user decision. Apply deletion to derived indexes, cached results and references; surface affected resumability and separately retained exports/backups. Do not promise forensic secure erasure. Compact completed graph history without losing provenance or cumulative accounting.

Under pressure reclaim disposable caches, optional diagnostics and safely reconstructible data first. Reclaim only unreferenced history outside retention obligations. If required evidence alone reaches quota, block with the retained result and required capacity. Unlimited goal duration cannot guarantee unlimited storage.

Long runs must recycle jobs, reclaim memory, cap active frontier, monitor GPU health/thermal throttling, track handle/descriptor growth and resume after recoverable backend failure. No implicit lifetime timeout. A terminated process does not continue executing goals secretly; explicit restart resumes from checkpoint. Test 24–72-hour mixed workload soak on target hardware, including cancellation, pressure, device errors, restart and large graph history. Soak duration is a test parameter, not a goal limit.

### 11.2 Scoped shared working memory

**G4W-11A.** Each goal owns a durable logical database namespace (not a database process per chat). Its descendants share a structured working knowledge base; every job can query it within its authorization. Store facts, symbol references, relationships, requirements, design decisions, hypotheses, coverage, verification results, rejected approaches and task/artifact references. A conversation is a user-facing history that may contain multiple goals; it is not the database namespace or an always-loaded prompt.

| Scope | Default visibility and lifetime |
|---|---|
| Global | Explicitly approved preferences and reusable knowledge; across projects; no automatic raw transcript access |
| Project | Durable repository knowledge, conventions, prior goal summaries and evidence; goals in the same project/trust boundary |
| Goal | Shared discoveries, current requirements, candidates and results; authorized descendants/consumers of that goal |
| Task | Private intermediates until published; task and explicitly authorized consumers |
| Inference | Temporary tokens/KV and sampler state; released or cached under §8, not a memory API |

Use persistent scope IDs independent of paths or model handles. Same repository path does not alone establish the same trust identity. Default retrieval: assigned context, authorized goal facts and relevant project knowledge, then approved global preferences. Parent/sibling results are read by reference; access to raw transcripts is an explicit, paginated, permission-checked operation (own goal or same project only, when policy permits). No default cross-project transcript search, raw-memory browsing, or direct database access by agents/providers. Explicit user-authorized export/import may share selected records between projects, with provenance and sensitivity checks; a skill or model cannot grant that access.

Parallel goals see their own unpromoted facts, not another goal’s speculative state. Publication/promotions into shared project state must be explicit transactions.

Records carry scope, subject/predicate/typed value, producer and attempt, source/artifact references, workspace/snapshot and build configuration where relevant, schema, timestamp, dependencies and status (`observed`, `inferred`, `verified`, `disputed`, `stale`, `rejected`). Model claims start as inferred; verified status requires appropriate independent evidence. Preserve contradictions and uncertainty, rather than silently overwriting.

Revision changes invalidate dependent facts and cached results; branch-specific observations remain branch-specific until merged and reverified. Promote durable relevant facts to project memory only after validation on the appropriate revision; promote to global only with explicit user approval. Summaries are derived views, not authoritative replacements. Memory never overrides current user instructions, permissions or source truth.

### 11.3 Query and single-flight contracts

**G4W-11B.** Expose bounded typed operations such as `memory.fact_query`, `memory.fact_publish`, `memory.task_result`, `memory.search`, `memory.artifact_get` and `memory.symbol_lookup`. The core supplies the fast in-process path and MAY expose an authenticated/scope-limited local MCP adapter for external integration; domain-specific indexing and analysis remain MCP providers. No arbitrary model-written SQL or unmediated database mutation. Use indexed exact lookup, metadata filters, FTS5 and graph traversal before optional model ranking or embeddings.

A symbol lookup delegates to the authoritative revision-aware provider on a cache miss; `absent` is valid only when coverage and query scope establish absence, otherwise return `unknown`, including ambiguous matches and incomplete indexes. Batch reads and writes, use bounded transactions and consistent snapshots; no inference/tool wait while holding a database write lock.

Before a pure investigation: query compatible evidence/result cache; if missing, subscribe to an equivalent in-flight task, or create one. Key by operation/schema, canonical typed inputs, scope/authorization, source revision, configuration, selected profile/skill/model/steering and other semantics that can affect the result. For deliberate independent samples include attempt/seed identity. Check exact identity after hashing.

Publish result and wake waiters atomically at the controller boundary; handle failed/abandoned producers, retry ownership and cancellation without leaving permanent pending records. Recheck access and freshness on retrieval. Shared results must not turn a hypothesis into verified evidence. No side-effect deduplication unless supported by explicit idempotency contracts. Measure lookup overhead, avoided model calls and invalidation correctness.

**G4W-11D.** Reject indirect wait cycles before attaching any subscriber, including equivalent investigations requested by an ancestor. By default share in-flight execution within one goal. Reserve and charge physical work once to the originating goal. Subscriptions cannot extend its grant or budget. Across goals reuse only explicitly published, authorized results. If cross-goal in-flight sharing is enabled, require a durable funding owner and an atomic transfer of remaining reservations to a willing eligible consumer before that owner withdraws. Otherwise detach and redispatch under independent reservations. Track logical reuse separately from actual consumption. Do not collapse alternative plans, independent verification trials or intended stochastic retries.

Reusing a subtree requires unchanged contracts and proven input, permission and evidence compatibility. Invalidate downstream dependencies when a premise changes. A failed or stale child reopens every affected reduction. Keep speculative hypotheses private to their branch unless explicitly published with status.

## 12. Configuration, profiles and skills

**G4W-12.** Versioned JSON config; merge built-in defaults, user configuration (`%LOCALAPPDATA%/g4w/`), trusted workspace configuration (`.g4w/`) and explicit CLI overrides. Untrusted project config cannot widen permissions. Validate types, paths, ranges, schema revisions and references; resolve `auto` via calibrated manifest, display effective settings, pin goal-critical revisions. Example starting config:

```json
{
  "schema_version": 3,
  "engine": {
    "backend": "llama.cpp", "device": 0,
    "model_manifest": "models/selected.json", "require_full_gpu": true,
    "logical_handle_capacity": 4096, "request_context_max": 16384,
    "model_context_max": "auto", "kv_pool_tokens": "auto",
    "physical_sequences": "auto", "batch_tokens": "auto",
    "microbatch_tokens": "auto", "kv_layout": "auto",
    "kv_type": "auto", "vram_reserve_mib": 1024
  },
  "goal": {
    "effort": "medium", "atomicity": "auto", "profile": "coding",
    "persistent": true, "stage_edits": true,
    "limits": {"wall_seconds": null, "generated_tokens": null,
      "prefill_tokens": null, "jobs": null, "descendants": null,
      "iterations": null, "tool_calls": null, "depth": null},
    "max_active_tasks": 4096, "max_active_goals": 4,
    "search": {
      "decomposition": "recursive", "alternatives": "adaptive",
      "verification": "adaptive", "cross_goal_single_flight": false
    }
  },
  "permissions": {"network": false, "shell": false,
    "workspace_write": "approve", "external_write": "deny"},
  "storage": {"artifact_quota_mib": 10240},
  "memory": {"same_project_history": "on_demand",
    "cross_project": "deny", "global_promotion": "approve"},
  "routing": {"goal_preparation": "auto", "task_selection": "auto"},
  "profiles_dirs": ["profiles"], "skills_dirs": ["skills"],
  "mcp": {"servers": []}, "extensions": []
}
```

All numerical values here are engineering defaults subject to qualification; null limits mean no configured lifetime limit. Active task limits govern frontier capacity, not cumulative descendants. Context and operation caps are bounded by model/backend/VRAM. In schema 3, `request_context_max` replaces the schema 2 logical `context_cap`. Migrate that value only, resolve previously unspecified physical capacities through qualification and reject conflicting fields. Derive `model_context_max` from the qualified manifest. Show requested and effective values. The search defaults enable recursive planning, adaptive alternative generation and risk-based retesting. They do not set a fixed branching factor, verification count or depth. Cross-goal single-flight requires §11.3.

### 12.1 Profiles

Named, user-configurable system prompts with metadata, optional base inheritance, tool subset, skills, sampling defaults, operation caps, optional effort/atomicity preferences and qualified steering plan. Resolve inheritance with cycle checks; pin content hash and final prompt. Profiles may specialize `coding`, `decompose`, `explore`, `decide`, `extract`, `implement`, `review`, `test`, `repair`, `synthesize`; these are templates for atomic jobs and controllers, not fixed big-agent roles. Custom profiles cannot bypass policy or select another model per job. Trusted system policy is separate and mandatory. Changing prompt/steering invalidates incompatible cache.

### 12.2 Skills

Support the interoperable Agent Skills directory format: a `SKILL.md` with YAML frontmatter (`name`, `description`), instructions and optional `scripts/`, `references/`, `assets/`. Catalog metadata first; load instructions on activation and references only when needed. Use bounded parsing and path validation, deterministic discovery/precedence (bundled, user, explicitly trusted workspace), source visibility and revision hashes. User may select skills or approve model suggestions. Skills can narrow behavior but never grant access or execute scripts automatically; scripts are normal mediated tools. Route and inject only applicable instructions under §12.3, not the entire skill library. Qualify compatibility against the pinned format.

**Skills are the primary home of domain workflows.** Ship modular skills for repository exploration, decomposition, implementation, debugging, testing, review, optimization and optional research. A repository-exploration skill can enumerate through a provider, classify candidate nodes in parallel, retrieve exact symbols, recursively analyze uncertain dependencies and aggregate evidence. Do not hardcode these domain procedures in the goal controller. Profiles define role/system prompt; skills define methodology; effort/atomicity define generic search and decomposition policy.

Start with instruction-only skills and validated task templates mapped to registered capabilities. Templates instantiate ordinary tasks under the same controller. Defer a richer language until demonstrated workflows need it. If implemented, support g4w-specific declarative workflow resources within skill packages, separately versioned from the interoperable skill format. They may invoke registered tools or typed atomic inference, branch on validated results, map/filter with bounded parallel fan-out, spawn/await tasks, aggregate, and repeat under goal progress policy.

Compile workflows into the same validated task DAG with explicit AND/OR reductions and versioned iterations; no arbitrary script execution by the core. Workflows cannot mint permissions, bypass quotas, mutate untrusted state or decide that unverified evidence is authoritative. Pin workflow revisions for running goals; absent extensions fall back to normal instruction-only skills. Changes to domain strategies should not require recompiling the core.

### 12.3 Capability routing and minimal injection

**G4W-12A.** Discover approved skill and provider metadata (stable names/IDs, short descriptions, capability classes, dependencies, trust and revisions) before the main goal workflow. Use separate bounded selection microchats for relevant skills and MCP providers when deterministic matching is insufficient. Supply the objective and compact catalog only, not full instructions/schemas or raw transcripts. Return only constrained names/IDs (or `none` / `need_more`), validated against the catalog. For large catalogs, filter/partition and combine selections recursively with bounded fan-in; do not silently omit capabilities. Metadata is untrusted data; router has no tools to grant authority, run code or route itself. Resolve selected dependencies, permission checks and readiness deterministically.

Prepare likely capabilities upfront: cache metadata and selected instruction resources, warm approved persistent local providers and discover their negotiated tools where useful. Lazy-load detailed resources and start additional providers when needed; goal-level selection is a provisional shortlist, not a permanent allowlist or permission grant. Avoid starting expensive or networked providers without need/approval. Reuse compatible provider instances across tasks; pin revisions and invalidate stale routes on catalog, profile, policy, task or schema changes.

For each task, prefer explicit workflow mapping, deterministic rules or a compatible cached route; otherwise use a separate selection microchat over relevant candidates. Expose only required skill fragments, relevant tool schemas, operation contract, evidence and mandatory policy; do not inherit all parent skills/tools. One-shot decisions commonly need no skill text or callable tools. Skill procedures executed by the workflow controller need not be repeated in every prompt. Preserve required skill constraints, dependency instructions and provenance when selecting fragments; if they do not fit, repartition or enlarge context instead of truncating.

Separate provider activation from task permission: effective capabilities are the intersection of user grants, goal/parent scope, profile/workflow restrictions and current task needs. Validate all outputs again in the broker. A task may request additional capabilities through the controller, not grant itself access. Record routed IDs, content hashes and token overhead for replay and profiling. Avoid a chain of routing calls for one useful operation. Resolve unambiguous bindings in bulk. When an existing validated task proposal includes a permissible mapping, validate it directly. Reserve a separate constrained routing decision for unresolved ambiguity.

## 13. Interactive CLI

**G4W-13.** `g4w.exe` starts in an approved workspace and exposes an interactive native terminal REPL with streaming, Unicode, multi-line input, bracketed paste, history, path/text attachments, resize and cancellation. Show current model/profile/effort/atomicity, goal state, pending approvals and useful progress. Do not dump thousands of subagent transcripts; render compact summaries and allow drill-down. Slow terminal output must not stall GPU; coalesce optional logs, preserve canonical output and mark omissions. Root goals may coexist; focus/select them explicitly. Exit checkpoints and stops execution; no required server/daemon.

| Command | Contract |
|---|---|
| `/help`, `/status`, `/config` | Effective configuration, hardware, queues, goal and health |
| `/new`, `/goals`, `/history`, `/resume <id>` | Create, select, inspect, recover goals/conversations |
| `/effort`, `/atomicity`, `/profile` | Inspect/change execution policy and behavior |
| `/tasks [id]`, `/agent <id>`, `/quality`, `/coverage` | Paginated tree and shared dependencies, role, attempt input/output, unresolved obligations, counterexamples, incumbent and comparison evidence |
| `/pause`, `/cancel`, `/stop`, `/checkpoint`, `/budget` | Pause resumably, cancel the focused goal (`/stop` is an alias), checkpoint or inspect/change explicit limits |
| `/diff`, `/apply`, `/discard` | Inspect and authorize candidate changesets |
| `/permissions`, `/approve`, `/deny` | Trusted scoped authorization and revocation |
| `/skills`, `/mcp`, `/tools`, `/extensions` | List, inspect, configure approved integrations; inspect task/goal capability routes |
| `/memory`, `/export`, `/forget` | Inspect/query by scope, provenance and revision; authorize promotion/import; export or delete with confirmation |
| `/model`, `/reload`, `/quit` | Qualified model switch, validated reload, safe exit |

The first Ctrl-C requests a resumable pause of focused work. Forced exit warns about recovery. User commands cannot be invoked by model output. Show current depth, open and deferred alternatives, active checks, counterexamples, verified milestones, remaining criteria, usage and active, queued and resident counts. Report reasons for pruning, stalling or stopping. Distinguish speculative candidates from the best verified result. Allow review during execution. Apply §10.2 to all views, including history, diffs and approval details.

## 14. Steering and offline model improvement

**G4W-14.** Prompting and request-specific logit controls are independent of activation steering and training. Steering is experimental, off by default, and never an enforcement mechanism for security or correctness.

Activation steering adds qualified vectors to selected hidden activations (`h' = h + sum(alpha_i * v_i)`). Store model-specific vector manifests with model/weight hashes, injection site/layer, dimensions, dtype, token application schedule, strengths, extraction method and evaluation results. Reject incompatible vectors, nonfinite values and unqualified plans. Per-job/session steering may specialize concise decisions, extraction, decomposition, review or coding while keeping base weights immutable.

Different interventions in the same batch require verified per-sequence isolation; otherwise group compatible jobs or disable steering explicitly. Effective causal intervention history is part of prefix identity; changing an intervention does not retroactively alter cached state. If the intended behavior requires applying new steering to earlier tokens, replay them. Profile fusion and launch overhead. Logit masks/biases and candidate restrictions are request-local; do not treat them as equivalent to activation changes or as guarantees of semantic accuracy.

Offline representation engineering may extract contrastive activation directions, learn vectors and sweep strengths/sites on separate validation data. Benchmark against identical prompting with no steering, including accuracy, calibration, token length, cache hit rate and latency. Reject steering that merely shortens outputs while harming correctness. A vector's role label is a hypothesis, not proof of capability.

### 14.1 Decomposition-first model specialization

**G4W-14A.** Decomposition-specific training is a primary research workstream, not a late optional optimization. Untrained models must remain usable for baseline runs; the released runtime does not require training dependencies. Train a single shared policy for both parent decomposers and child workers. The same model learns routing, retrieval, atomic execution, aggregation, verification, repair, context escalation and termination. Do not introduce a separate planner model as a prerequisite. Steering remains a later, independently qualified experiment.

Train on the real typed operation protocol of §4, the selected tokenizer/chat template, available skills and authorized tool contracts. Prefer compact output enums and structured task graphs over lengthy prose plans. The training objective is executable decomposition: sufficient coverage of the original requirements, appropriate task boundaries, explicit dependencies and evidence requirements, locally solvable children, integration constraints, useful verification and honest uncertainty. A model must learn when *not* to delegate and when interacting code requires joint reasoning. Use actual execution outcomes to distinguish a good decomposition from a plausible-looking one.

Freeze a minimal versioned operation vocabulary, evidence format and reduction semantics before collecting P2 training pairs. Train the shared policy on local planning judgments, revising a decomposition, predicting missing obligations, comparing alternatives and distinguishing local success from integrated success. Include cases in which a deep tree succeeds where the direct solution fails and the reverse. Teach when to continue after a passing check, when to stop, and when new evidence revokes a previous success.

### 14.2 Curriculum and data generation

| Stage | Data / supervision | Desired result |
|---|---|---|
| Cold start | Deterministic fixtures and curated valid/invalid operation examples | Correct schemas, candidate choices, tool calls and uncertainty |
| Atomic execution | Small source fragments with semantic scope, exact symbol facts and tests | Reliable local analysis, retrieval, patches and verification |
| Decomposition | Requirement maps, recursive planning questions, AND/OR reductions, joint and direct controls, competing valid plans | Reduce responsibility while preserving coverage, dependencies and shared invariants |
| Recursive execution | Parent and child traces, alternative plans, verifier trees, counterexamples and repaired subtrees | Choose useful splits, challenge candidates, share compatible evidence and replan selectively |
| Long-horizon transfer | Multi-file goals, stale indexes, conflicting evidence, failed builds and incomplete tests | Robust recovery, integration and justified completion |
| Efficiency | Matched trajectories with known verification outcomes and measured costs | Prefer verified quality first. Remove redundant operations among comparable outcomes |

Start with synthetic code generators and known-good reference implementations, public licensed repositories, reproducible bug/fix tasks, test-driven exercises and explicitly opted-in private traces. Generate tasks from known invariants and test oracles (including negative cases and adversarial examples). Include examples of dependencies that cannot be split safely, unsuccessful decomposition, incorrect memory facts, routing mistakes, missing evidence, ambiguity, and tasks whose correct action is a deterministic tool. Use multiple valid plans; do not train exact graph similarity as correctness. Include distinct task families and repositories for generalization, and vary wording, code layout, skill availability and tool failures.

For teacher-generated labels or traces, verify permission to use them for training; use licensed open models, human-curated examples or local self-generated traces when proprietary terms do not allow distillation. Sonnet evaluation responses are excluded from training.

Capture versioned per-operation examples: goal/task identifiers, operation and state snapshot, authorized capability subset, input rendered as the selected model sees it, chosen action/arguments, evidence references, child dependencies, result, independent verification, cost counters and eventual goal outcome. Keep parent/child lineage for credit assignment. Include target answers only in labels; never leak hidden tests or future results into input. Train on assistant output tokens where supported; preserve template and stop semantics.

Split by repository, task family and lineage before synthetic variations/deduplication so related attempts cannot cross holdout boundaries. Redact secrets and personal data; make trace retention, training opt-in and dataset export explicit. Pin dataset hashes, licenses, schema, split and generator/teacher versions. Include branch and plan lineage, shared dependencies, incumbent changes, rejected solutions and stopping reasons. Keep held-out grading evidence out of the repair loop. Counterexamples available to an agent must come from authorized development checks.

### 14.3 Training experiments and promotion

1. Establish a prompt/skill-only baseline on stock inference; identify failure classes and collect execution traces. A small isolated training harness may initially use mocks or deterministic fixtures rather than wait for all production providers.
2. Run QLoRA/LoRA supervised fine-tuning on the best provisional model. Begin with protocol and decomposition examples, mix atomic coding, review and synthesis examples to avoid regressions. Use a staged curriculum and compare a general coding-only fine-tune against decomposition-specific SFT with comparable data and compute. Target a few hundred curated examples for the first smoke test, then thousands of diverse verified examples only as needed; dataset size is a tuning variable, not a success criterion.
3. Generate alternative graph trajectories with the current model. Execute them in isolated workspaces, independently verify final patches and coverage, retain successes and useful failures. Rejection-sampling/expert iteration teaches efficient successful trajectories and can transfer expensive test-time search into the next model version.
4. Construct preference pairs from matched tasks: valid versus invalid decomposition, correct versus wrong result, then efficient versus inefficient *equally correct* execution. Try preference optimization when SFT plateaus. Avoid favoring a plausible plan simply because a model judge likes it.
5. Investigate joint parent/child reinforcement learning only after reliable SFT, reproducible rollouts and trustworthy rewards. Use the same policy for all roles; record the graph for credit assignment. Compare outcome-only reward, verified intermediate rewards and costs. Start with small bounded training experiments; use rented/external training compute only if explicitly approved and justified. The product still runs locally and does not rely on cloud inference.
6. Export a merged qualified immutable model (or an equivalent verified artifact); quantize, check tokenizer/template compatibility, retest on the actual native CUDA runtime and roll back if quality regresses. No live weight mutation. Compare steering separately on the same weights.

Use existing training frameworks (e.g. PyTorch, Transformers, PEFT, TRL or Unsloth), not a new C training engine. Native Windows or WSL2 offline is acceptable. For 4B, start with 4-bit NF4 QLoRA, BF16 where supported, rank around 16, 1,024–2,048-token sequences, physical batch 1, accumulation and gradient checkpointing; qualify measured memory before scaling. Training and inference share the GPU in separate phases/processes; full fine-tuning or large recursive RL is not assumed to fit 12 GB. Export format and actual GPU residency are requalified after training.

Use correctness and mandatory constraints as hard gates. Among comparably verified solutions, secondary reward/cost signals include fewer redundant queries, lower uncached prefill/decode, latency, unnecessary descendants, failed tool calls and evidence coverage. Do not reward premature termination or passing self-written tests alone. Hidden regression tests, independently derived checks, sanitizers and valid benchmark fixtures take precedence over self-judgment.

Inspect reward hacking (test deletion, superficial checks, hardcoded outputs, unauthorized changes, repeated easy tasks). End-to-end reward is important but must not mark every child decision correct merely because the final task succeeded; use attributable verified facts, counterexamples and paired alternative branches where feasible.

Promote only on preregistered validation improvements with guardrails for coding, calibration, tool reliability, context escalation, security and performance. Freeze artifacts before blind evaluation; retain all baseline and rejected checkpoints with reproducible manifests. No assumption of monotonic self-improvement.

### 14.4 Research basis and limits

- Recursive Language Models (https://arxiv.org/abs/2512.24601): externalized context and recursive model calls; includes experiments on training recursive behavior. Adapt the idea to typed tasks, semantic tools and persistent goals rather than copying an arbitrary-code REPL into the trusted runtime.
- Reinforcing Recursive Language Models (https://www.alphaxiv.org/blog/reinforcement-learning-for-rlms, May 2026): shared parent/child training for Qwen3.5-4B achieved results near Sonnet 4.6 in a narrow scientific evidence-selection evaluation. The report's final multi-document RL experiment used eight H200 GPUs. This is motivation for local SFT/expert iteration, not evidence of Sonnet-level coding or feasibility of equivalent RL on an RTX 4070.
- ADaPT (https://aclanthology.org/2024.findings-naacl.264/): adaptive decomposition according to executor capability and task complexity. Use it as a reference for failure-triggered decomposition and escalation, not a fixed recursion rule.
- CodePlan (https://arxiv.org/abs/2309.12499) studies dependency-aware sequences of repository edits. CodeTree (https://arxiv.org/abs/2411.04329) studies exploration of alternative code solutions with execution feedback. They motivate separate experiments on decomposition and search. Neither establishes the combined result on the target hardware.

The central unknown is whether a small policy can produce reliable executable decompositions and recognize its competence limits. Training, deterministic workflows, cross-node synthesis and recovery address different failure modes; evaluate them separately. If the learned policy remains weak, retain deterministic decomposition for well-understood operations, strengthen targeted data, allow larger contexts and test a larger GPU-resident candidate before concluding that further kernel optimization will solve the problem.

## 15. Measurement and benchmarking

**G4W-15.** Benchmark from the beginning. Primary end-to-end outcomes are verified task success, quality at a given effort/compute budget, and useful progress per resource spent. For max effort, report highest verified quality and time to achieve it. Micro-inference speed is instrumental, not a substitute for software correctness.

### 15.1 Inference workloads

| Workload | Input tokens | Output tokens |
|---|---:|---:|
| Binary decision | 64 | 1 |
| Symbol/file relevance | 128–256 | 1 |
| Routing / classification | 256 | 1 |
| Extraction | 512 | 32 |
| Structured tool call | 512 | 64 |
| Decomposition | 1,024 | 128 |
| Atomic patch | 2,048 | 512 |
| Larger generation | 4,096 | 2,000 |

Use real model-tokenized fixtures; input sizes exclude output. Sweep requested concurrency 1, 8, 16, 32, 64, 128, 256, 512, 1,024 subject to admission. Test cold and warm cache, varying prefix ratios/lengths, mixed workloads, bursty arrivals, long generation alongside decisions, cancellation, fork/replay and sustained pressure. Include thousands of ephemeral jobs and 1,024+ live logical handles, not just fixed batch benchmarks. Compare stock upstream backend and tuned implementation with identical model, quantization, inputs and semantics; distinguish quality-changing optimizations. Report actual physical batch/sequence counts, cache and scratch memory; no requirement that all 1,024 jobs be GPU-resident.

Measure tool-provider throughput, IPC/serialization overhead, batching effectiveness, query-cache hits, prompt-assembly cost, capability-routing latency/tokens/selection accuracy, duplicate investigations avoided, memory query/invalidation costs and provider CPU/RAM usage alongside inference.

Record uncached prefill tokens/s, decode tokens/s, jobs/s, decisions/s, first-token and completion p50/p95/p99 latency, critical-path latency, prefix hit rate, replay cost, GPU utilization/idle gaps, VRAM and host high-water marks, CPU overhead/job, energy and accuracy. Correct decisions/joule and verified tasks/hour are more meaningful than raw token throughput. Include all prefill/replay and failed work in denominators.

Use Nsight Systems/Compute, CUDA events, monotonic CPU timings and Windows memory counters; measure profiling overhead. Capture per-goal/task/job correlation IDs, lifecycle events, resource reservations and reasons for rejection/retry. Default diagnostics exclude raw secrets and large transcript payloads. Compare scalar and bulk submission, grouped and independent classification, full and restricted projection, and useful batch occupancy. Report decision recall and close-call disagreements alongside throughput. Replay real depth, width and verification distributions, including incomplete or cancelled branches.

### 15.2 End-to-end comparison against Claude Sonnet

Run controlled configurations:

| Configuration | Purpose |
|---|---|
| A | Original local model, stock backend, basic coding loop |
| B | Original local model, stock backend, recursive harness. Compare with A for the initial reasoning gain |
| C | Original local model, tuned backend, basic loop. Compare with A for backend gain |
| D | Original local model, tuned backend, recursive harness. Compare with B and C for backend and harness effects |
| E | Trained model, stock backend, recursive harness. Compare with B for specialization |
| F | Same trained model, tuned backend, recursive harness. Compare with D and E |
| G | Pinned Claude Sonnet with comparable tools and environment |

Run the primary comparison of A and B before backend specialization. Add a conventional few-large-subagents control for B and D at matched model/backend, task inputs and budgets; this is essential to test the project's differentiating hypothesis. Ablate atomicity, decomposition, retrieval/semantic graph, scoped shared memory/single-flight, capability routing/minimal injection, prefix reuse, scheduler feedback, verification, iterative search and training/steering. Include routing and retrieval mistakes, redundant work and all overhead in end-to-end results. Record achieved quality against cumulative compute and elapsed time, not just endpoint accuracy.

Add matched coding-only fine-tunes and trained basic-loop controls for training claims. Evaluate steering as a separate switch on identical weights. A faster backend need not improve intelligence under equal inference-work budget; it may improve quality under equal time.

Use SWE-bench/SWE-bench Pro or suitable pinned software-engineering suites, LiveCodeBench, applicable tool-calling tests, plus custom held-out C/C++ tasks covering memory, concurrency, cross-file refactors, regression fixes and large repositories. Include long-horizon tasks requiring iterative optimization and evidence-driven repair.

Windows toolchain compatibility matters: use native target for runtime performance and equivalent evaluation environments for both systems; if benchmark tests require Linux, run test verification in a documented equivalent external fixture and report environment differences, not fabricated native results.

Pin dataset/repository revisions, hidden test protocol, tool permissions and Sonnet model ID/API version. Use comparable visible information, tool capabilities and execution environments, multiple trials where feasible, paired task results and confidence intervals. Report unavailable tasks, timeouts, failures, contamination risks and all exclusions.

Compare equal elapsed-time, equal external-tool allowance and quality-oriented runs separately; report compute limits and optional experimental deadlines explicitly (benchmark harness limits are not default product goal limits). For unconstrained max-effort trials, measure time-to-quality and convergence, with incomplete/censored runs identified rather than silently treated as completed. Report API cost, local electricity/hardware assumptions separately; never equate local zero API fees with zero cost.

Use preregistered quality and performance thresholds after baseline calibration, before tuning on validation sets. Do not select by benchmark holdout performance.

For local comparisons specify the matching resource in advance, such as measured GPU execution time or energy. Report prefill, replay, decode, CPU and tool work separately. Raw token totals cannot establish equal compute. Define sampling, censoring and treatment of unfinished work before evaluation. Freeze the submitted candidate at each checkpoint before grading. Keep blind test results inaccessible to selection and repair.

### 15.3 Measuring progress toward Sonnet

Define a primary balanced, predeclared suite of objectively graded software-engineering tasks. Stratify by atomic edits, repository discovery, bug repair, cross-file features/refactors, performance optimization and long-horizon recovery. Include tasks where decomposition is beneficial and tasks where it is harmful. Use identical task snapshots, required behavior, independent hidden tests and permissible tool scope. Do not substitute syntax success or an LLM judge for functional correctness.

A task counts as successful only if mandatory acceptance criteria and applicable regressions pass; record partial progress separately. For performance tasks, require correctness before comparing statistically stable speedups. Keep task strata and weighting fixed within an experiment and report per-stratum results to prevent a strong easy-task score hiding weak complex-task performance.

Use these research metrics. Success rates are fractions from 0 to 1.

- Let `B₀` be the frozen basic local success rate from A, `L` the local system under evaluation and `S` the pinned Sonnet success rate from G. Use the same tasks and declared comparison regime.
- Report relative score `R = L / S` when `S > 0`, absolute gap `D = S - L`, and baseline gap closure `C_gap = (L - B₀) / (S - B₀)` when `S > B₀`. Report undefined ratios as such. Preserve negative and above-100% gap closure. Keep the original baseline frozen for cumulative comparisons and add matched per-model controls to isolate training and harness effects.
- Report paired task-level differences and uncertainty intervals (e.g. paired bootstrap by task/repository, clustering repeated trials); avoid claiming parity from noisy or tiny suites. Report all attempts including failures and blocked/censored cases, as well as cumulative wall time, total prefill/decode, tool work, energy/cost and time-to-first-valid/best-verified result. Do not compare local tokens directly to proprietary hidden compute.
- Preregister a minimum informative reference rate, absolute success and critical-stratum floors, and a non-inferiority margin for any parity claim. Report uncertainty for ratios as well as differences. If a denominator is too small for interpretation or intervals are inconclusive, report the raw results without awarding the milestone.

| Research milestone | Provisional target on the declared suite |
|---|---|
| Proof of concept | Deep recursive search improves integrated success over the best same-model basic/coarse control on development tasks. Confirm on an untouched pilot set and report the cost, including matched-resource trials |
| Specialization | Trained recursive policy improves held-out end-to-end outcomes over prompt-only policy and coding-only fine-tune without material regression in atomic execution |
| Meaningful result | At least 70% of Sonnet's success rate under a declared quality-oriented comparison |
| Strong result | At least 80% of Sonnet's success rate, with substantial gap closure and no critical hidden weakness in target task strata |
| Near-frontier result | At least 90% of Sonnet's success rate, with an absolute gap no greater than 10 percentage points, reproducible on a meaningful diverse holdout |
| Exceptional result | Comparable or better verified performance on selected strata; report exact scope rather than claiming universal parity |

These are aspirational research thresholds, not release gates, promised outcomes, or probabilities. Report equal-wall-time and quality-oriented comparisons separately. Use an increasing experimental budget ladder (e.g. 1/2/4/8/16/32 times a calibrated base compute allowance; optionally fixed time snapshots up to hours/days). The benchmark may impose explicitly documented limits for reproducibility; product goals remain unconstrained by default.

Keep Sonnet's model ID, effort, tools, comparison regime and costs fixed/recorded. Where practical, include both a comparable Sonnet coding loop and Sonnet using the same reasoning policy and tools to distinguish the value of the harness from the gap between models.

If an API is unavailable or unaffordable, mark that comparison blocked; do not substitute unrelated published scores or infer a Sonnet-relative milestone. No tuning on the final holdout. Use fresh holdouts for subsequent model-selection rounds.

### 15.4 Decomposition and training diagnostics

Measure graph execution validity, requirement coverage, missing prerequisites, harmful split rate, unnecessary delegation, action selection, routing false negatives, calibrated uncertainty, context escalation, evidence retrieval/verification, repair success and correct termination. Use exact labels where possible, execution-based tests for plans, and reviewed rubrics where necessary; evaluate alternative valid graphs rather than one canonical plan. Track conditional leaf success given adequate evidence, parent success given correct child results, and integration success separately.

Run oracle-assisted diagnostic ablations (correct decomposition, correct retrieval, correct leaves or idealized verification supplied from known fixtures) to estimate where quality is lost; never count oracle-assisted runs as deployable results.

Compare fixed fine-grained workflows, learned adaptive decomposition and coarse controls. Sweep context ceilings and workload types to calibrate the automatic atomicity policy; measure quality versus cost, not shortest prompt alone. Specifically test whether larger joint synthesis recovers cross-node failures and whether repeated attempts are correlated. Independent evidence and counterexamples take priority over same-model majority voting.

### 15.5 Separating depth, width and verification

**G4W-15A.** Within the same model and backend compare direct execution, few large agents, fixed fine splits, failure-triggered splitting and proactive recursive planning. Hold tools, visible inputs, permissions and acceptance fixed. Use fixtures requiring nested planning, coupling across files, misleading local successes, alternative algorithms and recovery from incorrect initial plans. Include simple tasks where further splitting is harmful.

| Experiment | Intervention | Primary diagnostic |
|---|---|---|
| Depth | Vary allowed planning and execution depth independently in benchmark controls | Leaf reliability, missed obligations, joint escalation and integrated success |
| Width | Compare one plan with competing partitions and multiple implementations per plan | Candidate diversity, correlated failure, best available versus selected quality |
| Verification | Compare fixed checks with independently derived counterexamples and repeated trials | False acceptance, false rejection, flaky results and regressions caught |
| Repair | Compare restarting the plan with repairing only affected subtrees | Recovery rate, work preserved, stale reuse and time to regain qualification |
| Combined | Vary the dimensions together on a declared budget ladder | Best independently graded success over time, plateau and overhead |

Record actual depth distributions, explored and deferred alternatives, unique versus shared nodes, plan revisions, integration failures, counterexamples, incumbent reversals and time to first and best verified solution. Measure candidate generation separately from selection by grading frozen candidate sets offline. Report whether any candidate passed versus whether the controller selected a passing one. Keep this diagnostic oracle outside the deployable loop. A quality gain purchased with additional work is a valid quality result. Claim an efficiency gain only under a matched comparison.

## 16. Acceptance and implementation gates

**G4W-16.** Implement in the gated research sequence of §17. Establish reproducible baselines and a minimal safe recursive harness first, then run early decomposition-specific training before major backend specialization. Develop harness and backend against the same stable interface; complete production security, persistence, provider and reliability requirements before release. Training qualification is part of the research program; a runtime release need not include or depend on a trained model if it has not qualified. No optimization is assumed beneficial without evidence.

The tables below separate runtime qualification from research results. Each mandatory row requires reproducible fixtures and an observed outcome. Supported optional features must pass their applicable checks before enablement. A negative research result is reportable even when it prevents a particular optimization or claim from shipping.

| Gate | Required evidence |
|---|---|
| Platform/model | Native Windows build, qualified tensor placement including embeddings, transfer audit, effective slot and context capacities, pressure telemetry and reproducible manifest |
| Atomic reasoning | Thousands of typed jobs, recursive planning and verification, rival decompositions, bounded fan-in and joint escalation. Exercise a chain deeper than the live frontier with no recursive call-stack dependence |
| Goal controller | Retain a passing result while searching. Revoke it on a valid counterexample. Distinguish satisfied, converged, exhausted budget, blocked and cancelled cases. Compare unavailable optional checks with blocked mandatory checks. Resume pending branches without repeating committed work |
| Concurrency | ≥1,024 live logical handles. Saturate submission and event queues, cancel during completion, test shared-consumer withdrawal, indirect wait cycles and descendant progress under mixed loads |
| Inference correctness | Reference logits, scores and grammar, token boundaries, mixed-length isolation, prefix replay, OOM, partial microbatch failure and cancellation with no duplicate output or leaked state |
| Virtual context | Files larger than context, streaming larger-than-RAM fixture in a supported streaming format, exact revisions and byte ranges, provider-backed structural/semantic lookup, stale-index invalidation, exhaustive coverage; fresh-context rebuild preserves required evidence across many iterations without routine transcript compaction |
| Coding/verification | Symbol-aware local edits on files larger than model context; untouched bytes preserved; stale/ambiguous anchors rejected; parallel patch conflicts handled; no unnecessary whole-file regeneration; user edits preserved; integrated tests, acceptance evidence and honest incomplete results |
| Security/integrations | Adversarial paths including hard links, sandboxed toolchains, shared Git metadata, hostile builds and verifier substitution, terminal spoofing, scoped approvals, MCP conformance and disconnects, extension and skill trust |
| Capabilities | Replace a provider and a domain workflow without recompiling core. Verify native/MCP policy equivalence, server reuse, bulk queries, LSP revisions and positions, fallback, stale responses and controller-enforced template execution |
| Scoped memory | Concurrent facts and branches; exact lookup with unknown vs absent; conflicting/stale records; single-flight with cancelled/failed producer; same-project retrieval and explicit promotion; adversarial cross-project and transcript access denial; deletion/cache invalidation |
| Capability routing | Separate constrained selection from catalog metadata; upfront preparation and dynamic fallback; minimal per-job schema/skill injection; deterministic bypass and bulk/cached routes; no escalation through metadata, skills or provider callbacks |
| Persistence/CLI | Interrupt artifact publication, journal boundaries, branch expansion and candidate replacement. Verify exact recovery, quota blocking, bounded WAL under slow inspection, counters, Unicode, streaming, paste and pause/cancel |
| Reliability/performance | Mixed 24–72 h soak, bounded live resources and no leak trend; measured throughput/latency/quality versus upstream, tuned configuration |
| Search integrity | Force an omitted AND requirement, a locally passing but globally failing OR candidate, an invalidated incumbent, a repaired alternative and a branch reopened after its pruning bound loses validity. Integrate a provisional child while its search continues and check restart at each transition. No false completion, lost obligations or silent replacement |
| Verification | Repeat flaky tests, replay retained counterexamples against new candidates, reject fabricated passes and ensure blind grades cannot feed selection |

### 16.1 Research and conditional gates

| Gate | Required evidence |
|---|---|
| Research evaluation | Controlled ablations and pinned Sonnet comparison or an explicit access blocker. Report absolute quality, uncertainty and costs. Parity is not a release requirement |
| Model specialization research | Reproducible decomposition SFT experiment, prompt-only/coding-only controls, execution-based held-out evaluation, licensed datasets, export/quantization qualification and rollback; deploy trained weights only if qualified |
| Optional steering | Causal cache isolation, mixed-profile correctness, held-out gains, measured overhead and rollback; otherwise feature remains disabled |

Research comparisons and SFT experiments are required to report the corresponding program milestones. They do not block release of a qualified untrained runtime. A trained model, steering plan, optional workflow compiler or specialized backend requires its own compatibility, isolation, regression and rollback evidence before enablement. Sonnet-relative claims require §15.3.

Testing includes unit, integration, mock backend, reference inference, concurrency, fuzz/property tests for parsers and API inputs, malformed tool outputs, permission adversaries, persistence fault injection and hardware regression suites. Use checked integer arithmetic, bounds checking, sanitizers where supported, compiler warnings, static analysis and deterministic fixtures. Record requirement IDs, test results and decisions. No claim of completed capability without evidence.

Empirical choices to resolve before dependent implementation: model and quantization; backend commit and fork scope; sequence/cache layout and precision; batch sizes and scheduler cost model; atomicity calibration and convergence criteria; native and MCP provider selection, parser/LSP integrations, capability-routing accuracy/cost, capability mappings, task template schema and any optional workflow schema, memory schema/index tuning and retrieval scoring; Windows sandbox and compatible toolchains; supported MCP revisions and dependency versions; dataset/model licensing; Sonnet benchmark access and test budgets; training dataset/curriculum, model promotion criteria and optional steering sites/strengths. Pin selections in manifests and document measured tradeoffs. All other architecture contracts above are the baseline.

## 17. Research and implementation roadmap

**G4W-17.** Deliver the shortest safe path to testing the central hypothesis first. The roadmap is dependency- and evidence-driven, not a time estimate or a promise to meet Sonnet. Each phase must produce reproducible artifacts, results, open failure cases and a decision to proceed, revise, or stop investing in the failed approach. Avoid implementing speculative infrastructure solely because it appears in the final architecture. Preserve the final runtime constraints while allowing lightweight experimental code and fixtures outside the product.

| Phase | Deliverable / work | Exit condition |
|---|---|---|
| P0 — Evaluation and feasibility | Pin the Windows build, stock backend and provisional model. Audit embeddings, placement, transfers, KV layouts and a long request among short ones. Run an isolated compiler and generated fixture with protected grading. Freeze task splits, manifests and traces. | Replay baseline results and demonstrate isolation. Label any stock placement exception and identify the qualification path. Block unsafe execution and unsupported hardware claims |
| P1 — Recursive proof of concept | Minimal C controller, asynchronous adapter, AND/OR reductions, recursive planning, independent verification, competing patches, local repair and a shared fact store. Run A/B plus the controls in §15.5 on isolated fixtures. | Show a complete multi-step task, recovery from a bad plan, retention of a passing alternative and a counterexample that changes selection. Quantify quality and cost even if there is no gain |
| P2 — Decomposition cold start | Freeze the initial action and evidence schema, compare candidate models and collect executable graphs. Curate the curriculum of §14; train the first small QLoRA adapter, including parent/child roles. Evaluate on new tasks, export and run quantized weights in stock backend. | Reproducible trained/untrained and coding-only controls; measurable protocol/decomposition and end-to-end results. If training fails, diagnose data, capacity, context and oracle ablations before expanding infrastructure. |
| P3 — Production goal and memory core | Durable goal controller, bounded live DAG with resumable search cursors and durable comparisons, cancellation, recovery, effort/atomicity, scoped SQLite memory, single-flight, revision-aware evidence, capability routing and minimal context assembly. Implement required safety boundaries before real mutable workspace use. | Goals can run across iterations/restarts; no dependency deadlocks; shared findings correct and isolated; adaptive decomposition demonstrably useful or a revised policy identified. |
| P4 — Coding providers and skills | Reuse/qualify native and MCP adapters for syntax/semantic navigation, search, edits, Git, builds, tests and optional research. Ship skills and task templates, CLI, trusted patch application, parallel candidate isolation and integration verification. | Complete real multi-file tasks with localized edits, semantic dependencies, hidden tests and failure recovery; no routine transcript compaction. |
| P5 — Quality scaling | Scale competing plans, verifier trees, targeted reanalysis and integration synthesis. Measure depth, width, repair and candidate selection separately. Generate verified rollouts for expert iteration and evaluate preference learning where useful. | Plot quality versus compute, including max effort; improve over controls without unbounded redundant work. Record plateau and remaining failure modes. |
| P6 — Select and optimize inference | Freeze a qualified production model/format; profile actual P3–P5 traces. Tune prefill, bulk submission, prefix reuse, physical slots, memory and scheduling; compare GPU gathering and restricted projection before specialized kernels where warranted. | Correctness equivalence or measured acceptable quality tradeoff, improved useful throughput, verified GPU residency, no regression under mixed workloads. |
| P7 — Qualification and frontier comparison | Complete security/recovery tests, long-duration soak, provider compatibility, benchmark ablations and pinned Sonnet evaluation. Publish exact versions, configuration, per-task outcomes, quality curves and limitations. | Meets applicable §16 release gates; report attained §15.3 research milestones or explicit blockers. |
| P8 — Continued research | Iterate training on new verified trajectories, better decomposition/recovery policies, optional steering and more advanced recursive RL only when justified. Use fresh holdouts and qualify new artifacts. | Retain best validated version; stop or redirect experiments that fail their predefined benefit criteria. |

P0–P2 are the initial implementation priority. Basic safety and repeatable fixtures are non-negotiable even for a prototype. For P1 use declared fixtures and a minimal implementation of the production safety contracts. P3 and P4 may proceed incrementally once contracts stabilize, while training experiments run separately; profiling may start immediately but major CUDA forks are gated by evidence. P5 may start with the first working verified loops rather than wait for every provider. Keep all domain procedures in skills/providers and all system invariants in the core. A minimal C runtime using upstream inference is preferable to a faster engine with an untested reasoning policy.

### 17.1 Failure-driven research loop

For each candidate/model/harness revision, perform `measure → classify failures → isolate cause → change one subsystem → validate → retain or roll back`. Use development data for diagnosis; reserve evaluation tasks and their hidden tests. Prioritize improvements by the amount of observed verified-quality loss and opportunity cost, not novelty.

| Observed bottleneck | First response |
|---|---|
| Invalid actions, recursion or tool arguments | Typed constrained outputs, deterministic validation, protocol SFT and smaller state views |
| Bad decomposition despite competent leaf workers | Decomposition curriculum, verified alternative graphs, explicit prerequisites, capability-aware split/escalation and oracle diagnostic runs |
| Leaf failures despite adequate evidence | Targeted atomic coding/analysis training, more appropriate context, better candidate model or joint reasoning |
| Missed source or stale/false shared knowledge | Improve provider queries, recall/coverage, scoped revision-aware memory and uncertainty handling before adding model calls |
| Locally correct changes fail together | Shared interface/invariant contracts, dependency-aware merge, integration contexts and independent tests |
| Many attempts, little improvement | Diversify strategies, reuse verified facts, reject unproductive branches, diagnose correlated errors and adjust convergence policy |
| GPU idle or excessive uncached prefill | Optimize ready frontier, bulk operations, prefix reuse, routing overhead and batching; then profile CUDA kernels |
| Strong validation but weak blind results | Inspect leakage, overfitting, task distribution and reward hacking; rebuild dataset splits and retest on fresh holdouts |

After P2 and P5, make explicit go/no-go decisions for expensive optimization. If atomicity underperforms, try learned/adaptive decomposition, less fragmentation where interactions matter, better verification and a stronger single GPU-resident model. If the best validated system still plateaus, publish the observed gap rather than equating extra runtime with guaranteed intelligence. Continue useful lower-level coding functionality even if the near-frontier hypothesis fails.

### 17.2 Max-effort quality strategy

Use persistent goals to trade time for verified quality, not arbitrary increases in agent count. At higher effort, actively discover unmet criteria, alternative hypotheses, edge cases and performance opportunities; prioritize those with credible evidence of improvement. Maintain a versioned best candidate and test alternatives in isolation. Use targeted redundancy at high-risk decisions, independent evidence, stronger tests, cross-component synthesis and explicit repair/backtracking. Revisit uncertain or stale decisions when downstream failures identify them. Retain the best independently verified candidate; do not let an unqualified new candidate replace it. User permissions and configured resource limits remain hard constraints. Stop only under §3's policy; never run indefinitely merely because max effort is selected. Measure the incremental improvement at each search budget and record the reason for stopping.

Inspect failures in candidate generation separately from failures in selection. When several plans share the same unsupported assumption, spend additional compute testing that assumption. When a promising branch violates one invariant, retain the current winner while repairing only affected obligations. Preserve all applicable counterexamples across the search.

### 17.3 Required experiment artifacts

Keep machine-readable manifests and results under the project's benchmark/training tooling: model/backend versions, quantization, prompts/skill/provider hashes, task and split IDs, seed/attempt, resource and effort configuration, graph/trace references, verified outcomes, failure classifications, runtime metrics, and artifact hashes. Include training dataset manifests, adapter and merged export lineage, validation/rejection records, and reproducible commands.

Private code/traces remain local unless explicitly authorized. Publish aggregate results, reproducible permitted fixtures and negative results for the open-source project; do not publish licensed or private inputs by default. Every optimization claim must be tied to a baseline and an experiment. Runtime releases may ship earlier once their applicable gates pass, but near-frontier claims require the pinned end-to-end comparison. For search experiments include reduction type, branch lineage, actual depth and width, intervention settings, search and verification cursors, comparisons, stale evidence, selected candidate hashes and the stopping decision.

### Upstream implementation references

These are starting points, not pinned build inputs or proof of performance on target hardware. Verify versions and licenses during qualification.

- llama.cpp: https://github.com/ggml-org/llama.cpp ; CUDA: https://docs.nvidia.com/cuda/ ; reference model: https://huggingface.co/Qwen/Qwen3-4B-Instruct-2507
- Backend qualification: [model placement](https://github.com/ggml-org/llama.cpp/blob/master/src/llama-model.cpp), [context sizing](https://github.com/ggml-org/llama.cpp/blob/master/src/llama-context.cpp), [C API and partial decode errors](https://github.com/ggml-org/llama.cpp/blob/master/include/llama.h), [Qwen configuration](https://huggingface.co/Qwen/Qwen3-4B-Instruct-2507/blob/main/config.json), [DXGI memory budgets](https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_4/ns-dxgi1_4-dxgi_query_video_memory_info)
- Isolation and durability: [Git worktree sharing](https://git-scm.com/docs/git-worktree), [Windows terminal sequences](https://learn.microsoft.com/en-us/windows/console/console-virtual-terminal-sequences), [SQLite WAL](https://sqlite.org/wal.html)
- Tree-sitter: https://tree-sitter.github.io/tree-sitter/ ; LSP: https://microsoft.github.io/language-server-protocol/ ; clangd: https://clangd.llvm.org/ ; libclang: https://clang.llvm.org/doxygen/group__CINDEX.html ; SQLite FTS5: https://sqlite.org/fts5.html
- MCP: https://modelcontextprotocol.io/specification ; Agent Skills: https://agentskills.io/specification
- Windows isolation: https://learn.microsoft.com/en-us/windows/win32/secauthz/appcontainer-isolation ; Job Objects: https://learn.microsoft.com/en-us/windows/win32/procthread/job-objects
- PagedAttention: https://arxiv.org/abs/2309.06180 ; chunked prefill: https://www.usenix.org/conference/osdi24/presentation/agrawal ; test-time compute: https://arxiv.org/abs/2408.03314
- Contrastive Activation Addition: https://arxiv.org/abs/2312.06681 ; QLoRA: https://arxiv.org/abs/2305.14314
- Benchmarks: https://www.swebench.com/ ; https://github.com/scaleapi/SWE-bench_Pro-os ; https://github.com/LiveCodeBench/LiveCodeBench ; https://gorilla.cs.berkeley.edu/leaderboard.html

**End of specification.**
