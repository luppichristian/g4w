# Experimental stock inference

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
