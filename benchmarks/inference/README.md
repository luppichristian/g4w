# Experimental stock inference

T09's [primitive protocol](p0_primitive_protocol.json) measures three fresh
processes, one warmup and five subsequent generations per process with the
compatibility-patched adapter. Each generation uses a fresh context. The frozen
results and model/backend identification are in
[the baseline record](../harness/p0_stock_baseline.json). Open times include
verification and loading, but do not clear the operating system file cache;
working-set measurements are host memory, not GPU residency. To repeat after
building the CUDA release target, provide a new output directory:

```powershell
py -3 benchmarks/harness/primitive_baseline.py --output 'out/my primitive baseline' --model 'out/models/qwen2.5-coder-7b-instruct-q4_k_m.gguf' --probe 'out/cuda release/Release/g4w_stock_baseline.exe' --runner 'out/pinned mock debug/Debug/g4w_trace_exec.exe'
```

The protocol pins the probe executable hash; a different build needs a new,
explicitly versioned protocol and cannot silently replace these measurements.

T04 uses the pinned [provisional manifest](qwen-provisional.json). It records
the source archive, official model, tokenizer and template digests. The
tokenizer range covers all consecutive serialized `tokenizer.ggml.*` metadata
entries, including each key and type; the template range is the raw UTF-8
template string. The C verifier hashes the whole file and those ranges using a
read-only handle that denies new write/delete opens. It passes the same handle
to the native adapter, which keeps it until model destruction.

The upstream GGUF's embedded tool-call example has doubled braces compared
with the publisher's tokenizer configuration. The reference utility exits
nonzero on this known mismatch. The adapter verifies both the embedded bytes
and a separately pinned copy of the publisher template, then explicitly uses
the latter for rendering. It supports the tested plain system/user fixture
only; it has no tool-message interface. This is not a production model or
placement qualification.

Unmodified upstream llama.cpp additionally treats the ordinary Qwen `</s>`
token as a control/end token. The publisher tokenizer returns `[522, 82, 29]`,
whereas the pinned stock backend returns `[128247]`. The adapter rejects that
behavior. The tracked `llama-qwen-normal-end-tag.patch` limits the upstream
heuristic for Qwen2 normal tokens, while preserving explicitly marked control
tokens and other tokenizer families. A second patch preserves a Qwen `</s>`
that the model explicitly declares as an end token; a vocabulary-only fixture
exercises that case. The original source and stock build are
retained as the experimental reference; the adapter uses the explicitly
identified patched backend. The regression checks both the literal tokens and
the real model's end-token classification. Other model families are not yet
qualified against the patch.

After separately provisioning Git, CUDA, the pinned toolchain and approved weights,
populate the source archive explicitly (or copy the exact archive from offline
media into the cache):

```powershell
cmake "-DCACHE_DIR=$PWD/out/dependency cache" -P cmake/populate-llama.cmake
cmake --preset win-cuda-release -DG4W_WITH_LLAMA=ON "-DG4W_TEST_MODEL_PATH=$PWD/out/models/qwen2.5-coder-7b-instruct-q4_k_m.gguf"
cmake --build --preset win-cuda-release
ctest --preset win-cuda-release -L '^T04$' --output-on-failure --no-tests=error
```

No source or model is downloaded at configure, build, test or startup. The
archive and extracted source tree are checked before and after the tracked
patch, and the patched tree is checked before backend compilation.
Deleting or replacing a failed build directory is an explicit operator action.
The model test is registered only when its path is supplied; inspect the CTest
count and `hardware` label before making a hardware claim. `win-mock-*` works
without the backend source, CUDA or model files.

The separate T05 tensor audit uses a private inspection API from this exact
llama.cpp revision and is a diagnostic only. It verifies the model before
loading, enumerates loaded tensor buffers and checks their names against the
GGUF tensor table. Run `ctest --preset win-cuda-release -L '^T05$'
--output-on-failure --no-tests=error`: its default placement control must
reject the CPU embedding, and its native embedding override must put every
enumerated weight on CUDA0. Buffer placement is not evidence of physical
residency or the absence of transfers under WDDM pressure.
The audit also samples this process's DXGI local-memory budget and usage before
and after load, and fails if it cannot identify exactly one NVIDIA adapter or
query its budget. It also samples during each full-cache and replay control.
These snapshots are not continuous pressure telemetry or residency evidence.
With the override it also creates empty partitioned and unified contexts with
1,001 requested tokens and three sequences, then reports the backend's queried
total and per-sequence capacities and a memory snapshot for each. The contexts
are destroyed between measurements. These are allocated capacities, not
occupied KV, proof of concurrent admission, or a maximum capacity measurement.
Each context also decodes three small independent sequences, checks their
reported contiguous position ranges, removes the middle sequence and checks
that the other two remain. Those logical ranges are not a physical KV-cell or
byte-occupancy measurement and do not test pressure or long generations.
It then fills sequence zero to the partitioned limit, or fills the unified
cache while sequence two retains three tokens. It checks that one more token
returns the backend's no-slot result and that processing resumes after space
is released. Inputs are repeated synthetic token IDs, not generated text or
an operating-system eviction test. The diagnostic also removes one sequence's
KV, reprocesses a fixed 129-token history twice and compares the final logits
within an absolute tolerance of 0.001. This is a small explicit-removal replay
control, not an end-to-end scheduler, cancellation or long-generation proof.
It also greedily selects and evaluates 16 tokens, removes the sequence, replays
the prompt and eight evaluated tokens, and checks that the next eight selections
match. This is a fixed-length diagnostic and does not apply end-of-generation
stopping rules or assess response quality.

For a separately captured Nsight Systems trace, export it to SQLite with
`nsys export --type=sqlite --output <file.sqlite> <file.nsys-rep>` and run
`py -3 benchmarks/inference/analyze_cuda_trace.py <file.sqlite>`. The script
summarizes explicit copies after the first recorded kernel; it does not identify
tensors, establish the end of model loading, or observe WDDM migration. Its
offline fixture checks run with `py -3 tests/integration/test_cuda_trace_analysis.py`.

For a WDDM SQLite export, `py -3 benchmarks/inference/check_wddm_trace.py
<file.sqlite>` conservatively checks for actual selected DxgKrnl allocation or
budget/usage events, rather than trusting profiler exit status or event-type
metadata. Its synthetic checks run with `py -3
tests/integration/test_wddm_trace_check.py`. A passing result is unqualified:
events may belong to other processes, capture may be incomplete, and neither
residency nor weight attribution follows. A transfer-only capture can be
rejected because the checker intentionally requires one of its listed events.
The installed Nsight recipe's help unexpectedly started a dependency download;
do not invoke it as an offline inspection step.

The tested Visual Studio build reports MSB8027 for two upstream files named
`llama.cpp`; the model source is included in a generated unity file and the
other is compiled separately. CUDA's driver import library requests the static
CRT even though its referenced loader uses Win32 APIs; the adapter link
excludes that default and uses the dynamic CRT. These observations apply to
the tested toolchain, not to an untested CUDA or compiler version.

For the independent publisher comparison, explicitly obtain the pinned
`tokenizer.json` and `tokenizer_config.json` from the reference revision in
the manifest and verify their hashes. Provision the Windows CPython 3.13 wheels
listed in `reference-requirements.txt` separately, then install from the local
wheel cache with `pip install --no-index --no-deps --require-hashes -r
benchmarks/inference/reference-requirements.txt --find-links <wheel-cache>`.
Run `compare_templates.py` with the model, tokenizer, config and the built
`g4w_model_preflight.exe` paths. It verifies those artifacts and reports both
plain and tool cases; exit 1 denotes a template mismatch. Its fixed public
inputs contain no repository data.
