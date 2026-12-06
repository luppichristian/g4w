// Experimental diagnostic tied to the exact pinned llama.cpp revision.
// It consumes a private upstream inspection function; it is not runtime ABI.
#include <llama.h>
#include <ggml.h>
#include <ggml-backend.h>
#include <gguf.h>
#include <windows.h>
#include <dxgi1_4.h>
extern "C" {
#include "model_verify.h"
#include "qwen_manifest.h"
}
#include <cstdio>
#include <cmath>
#include <cwchar>
#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

extern const std::vector<std::pair<std::string, ggml_tensor *>> &
llama_internal_get_tensor_map(const llama_model *model);

struct backend_guard {
    backend_guard() { llama_backend_init(); }
    ~backend_guard() { llama_backend_free(); }
};

static bool memory_sample(const char *phase)
{
    IDXGIFactory1 *factory = nullptr;
    IDXGIAdapter3 *chosen = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return false;
    for (UINT i = 0;; ++i) {
        IDXGIAdapter1 *adapter = nullptr;
        HRESULT result = factory->EnumAdapters1(i, &adapter);
        if (result == DXGI_ERROR_NOT_FOUND) break;
        if (FAILED(result)) { if (chosen) chosen->Release(); factory->Release(); return false; }
        DXGI_ADAPTER_DESC1 desc{};
        if (FAILED(adapter->GetDesc1(&desc))) { adapter->Release(); if (chosen) chosen->Release(); factory->Release(); return false; }
        if (desc.VendorId == 0x10de && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            if (chosen || FAILED(adapter->QueryInterface(IID_PPV_ARGS(&chosen)))) {
                adapter->Release(); if (chosen) chosen->Release(); factory->Release(); return false;
            }
        }
        adapter->Release();
    }
    factory->Release();
    if (!chosen) return false;
    DXGI_QUERY_VIDEO_MEMORY_INFO info{};
    HRESULT result = chosen->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info);
    chosen->Release();
    if (FAILED(result)) return false;
    std::printf("WDDM phase=%s budget=%llu usage=%llu\n", phase,
                static_cast<unsigned long long>(info.Budget),
                static_cast<unsigned long long>(info.CurrentUsage));
    return true;
}

static int sequence_length(llama_memory_t memory, llama_seq_id sequence)
{
    const llama_pos first = llama_memory_seq_pos_min(memory, sequence);
    const llama_pos last = llama_memory_seq_pos_max(memory, sequence);
    if (first == -1 && last == -1) return 0;
    if (first != 0 || last < first || last > 3) return -1;
    return static_cast<int>(last + 1);
}

static bool check_sequence_state(llama_context *context, bool unified)
{
    llama_memory_t memory = llama_get_memory(context);
    if (!memory) return false;
    for (llama_seq_id seq = 0; seq < 3; ++seq)
        if (sequence_length(memory, seq) != 0) return false;
    std::unique_ptr<llama_batch_ext, decltype(&llama_batch_ext_free)> batch(
        llama_batch_ext_init(context), &llama_batch_ext_free);
    if (!batch) return false;
    for (llama_seq_id seq = 0; seq < 3; ++seq) {
        for (llama_pos position = 0; position <= seq; ++position) {
            int32_t index = llama_batch_ext_add_token(batch.get(), seq, 0);
            if (index < 0 || !llama_batch_ext_set_pos(batch.get(), index, &position)) return false;
            if (position == seq && !llama_batch_ext_set_output_logits(batch.get(), index, true)) return false;
        }
    }
    if (llama_process(context, LLAMA_PROCESS_TYPE_DECODE, batch.get()) != 0) return false;
    llama_synchronize(context);
    int before[3], after[3];
    for (llama_seq_id seq = 0; seq < 3; ++seq) before[seq] = sequence_length(memory, seq);
    if (!llama_memory_seq_rm(memory, 1, -1, -1)) return false;
    for (llama_seq_id seq = 0; seq < 3; ++seq) after[seq] = sequence_length(memory, seq);
    std::printf("KV layout=%s before=%d,%d,%d after=%d,%d,%d\n",
                unified ? "unified" : "partitioned", before[0], before[1], before[2],
                after[0], after[1], after[2]);
    return before[0] == 1 && before[1] == 2 && before[2] == 3 &&
           after[0] == 1 && after[1] == 0 && after[2] == 3;
}

static int process_range(llama_context *context, llama_batch_ext *batch, int start, int count)
{
    llama_batch_ext_clear(batch);
    for (int i = 0; i < count; ++i) {
        llama_pos position = start + i;
        int32_t index = llama_batch_ext_add_token(batch, 0, 0);
        if (index < 0 || !llama_batch_ext_set_pos(batch, index, &position)) return -99;
        if (i == count - 1 && !llama_batch_ext_set_output_logits(batch, index, true)) return -99;
    }
    int result = llama_process(context, LLAMA_PROCESS_TYPE_DECODE, batch);
    llama_synchronize(context);
    return result;
}

static bool check_sequence_limit(llama_context *context, bool unified)
{
    llama_memory_t memory = llama_get_memory(context);
    std::unique_ptr<llama_batch_ext, decltype(&llama_batch_ext_free)> batch(
        llama_batch_ext_init(context), &llama_batch_ext_free);
    if (!memory || !batch) return false;
    const int limit = unified ? static_cast<int>(llama_n_ctx(context)) - 3 :
                                static_cast<int>(llama_n_ctx_seq(context));
    int filled = 1;
    while (filled < limit) {
        const int remaining = limit - filled;
        const int count = remaining < 128 ? remaining : 128;
        if (process_range(context, batch.get(), filled, count) != 0) return false;
        filled += count;
    }
    if (!memory_sample(unified ? "unified_full" : "partitioned_full")) return false;
    const int rejected = process_range(context, batch.get(), filled, 1);
    if (rejected != 1 || llama_memory_seq_pos_max(memory, 0) != filled - 1 ||
        llama_memory_seq_pos_max(memory, 2) != 2) return false;
    if (unified) {
        if (!llama_memory_seq_rm(memory, 2, -1, -1)) return false;
    } else {
        if (!llama_memory_seq_rm(memory, 0, filled - 1, -1)) return false;
        --filled;
    }
    const int resumed = process_range(context, batch.get(), filled, 1);
    std::printf("LIMIT layout=%s filled=%d rejected=%d resumed=%d\n",
                unified ? "unified" : "partitioned", unified ? filled : filled + 1,
                rejected, resumed);
    return resumed == 0 && llama_memory_seq_pos_max(memory, 0) == filled &&
           (unified ? llama_memory_seq_pos_max(memory, 2) == -1 :
                      llama_memory_seq_pos_max(memory, 2) == 2);
}

static bool check_sequence_replay(llama_context *context, const llama_model *model, bool unified)
{
    llama_memory_t memory = llama_get_memory(context);
    const llama_vocab *vocab = llama_model_get_vocab(model);
    const int32_t count = vocab ? llama_vocab_n_tokens(vocab) : 0;
    std::unique_ptr<llama_batch_ext, decltype(&llama_batch_ext_free)> batch(
        llama_batch_ext_init(context), &llama_batch_ext_free);
    if (!memory || !batch || count <= 0) return false;
    std::vector<float> original;
    for (int attempt = 0; attempt < 2; ++attempt) {
        if (!llama_memory_seq_rm(memory, 0, -1, -1) ||
            llama_memory_seq_pos_max(memory, 0) != -1) return false;
        if (process_range(context, batch.get(), 0, 128) != 0 ||
            process_range(context, batch.get(), 128, 1) != 0 ||
            llama_memory_seq_pos_max(memory, 0) != 128) return false;
        const float *logits = llama_get_logits_ith(context, -1);
        if (!logits) return false;
        if (attempt == 0) {
            original.assign(logits, logits + count);
        } else {
            float maximum_error = 0.0f;
            for (int32_t i = 0; i < count; ++i) {
                if (!std::isfinite(original[i]) || !std::isfinite(logits[i])) return false;
                const float error = std::fabs(original[i] - logits[i]);
                if (error > maximum_error) maximum_error = error;
            }
            std::printf("REPLAY layout=%s tokens=129 logits=%d max_error=%.9g\n",
                        unified ? "unified" : "partitioned", count, maximum_error);
            if (maximum_error > 0.001f) return false;
        }
    }
    return llama_memory_seq_pos_max(memory, 2) == (unified ? -1 : 2);
}

static llama_token greedy_token(llama_context *context, int32_t count)
{
    const float *logits = llama_get_logits_ith(context, -1);
    if (!logits || count <= 0) return LLAMA_TOKEN_NULL;
    int32_t best = 0;
    for (int32_t i = 0; i < count; ++i) {
        if (!std::isfinite(logits[i])) return LLAMA_TOKEN_NULL;
        if (logits[i] > logits[best]) best = i;
    }
    return best;
}

static bool process_token(llama_context *context, llama_batch_ext *batch, llama_token token, llama_pos pos)
{
    llama_batch_ext_clear(batch);
    int32_t index = llama_batch_ext_add_token(batch, 0, token);
    if (index < 0 || !llama_batch_ext_set_pos(batch, index, &pos) ||
        !llama_batch_ext_set_output_logits(batch, index, true)) return false;
    const int result = llama_process(context, LLAMA_PROCESS_TYPE_DECODE, batch);
    llama_synchronize(context);
    return result == 0;
}

static bool check_generated_replay(llama_context *context, const llama_model *model, bool unified)
{
    llama_memory_t memory = llama_get_memory(context);
    const llama_vocab *vocab = llama_model_get_vocab(model);
    const int32_t count = vocab ? llama_vocab_n_tokens(vocab) : 0;
    std::unique_ptr<llama_batch_ext, decltype(&llama_batch_ext_free)> batch(
        llama_batch_ext_init(context), &llama_batch_ext_free);
    if (!memory || !batch || count <= 0 || llama_memory_seq_pos_max(memory, 0) != 128) return false;
    llama_token generated[16];
    for (int i = 0; i < 16; ++i) {
        generated[i] = greedy_token(context, count);
        if (generated[i] == LLAMA_TOKEN_NULL || !process_token(context, batch.get(), generated[i], 129 + i)) return false;
    }
    if (!llama_memory_seq_rm(memory, 0, -1, -1) ||
        process_range(context, batch.get(), 0, 128) != 0 ||
        process_range(context, batch.get(), 128, 1) != 0) return false;
    for (int i = 0; i < 16; ++i) {
        if (i >= 8 && greedy_token(context, count) != generated[i]) return false;
        if (!process_token(context, batch.get(), generated[i], 129 + i)) return false;
    }
    if (llama_memory_seq_pos_max(memory, 0) != 144 ||
        llama_memory_seq_pos_max(memory, 2) != (unified ? -1 : 2)) return false;
    std::printf("GENERATED_REPLAY layout=%s accepted=16 matched=8\n", unified ? "unified" : "partitioned");
    return true;
}

int wmain(int argc, wchar_t **argv)
{
    if (argc != 3 || (std::wcscmp(argv[2], L"default") != 0 &&
                      std::wcscmp(argv[2], L"override") != 0)) return 2;
    FILE *opened = nullptr;
    if (g4w_model_verify(argv[1], &g4w_qwen_provisional_manifest, &opened) != G4W_MODEL_VERIFY_OK) return 2;
    std::unique_ptr<FILE, decltype(&std::fclose)> file(opened, &std::fclose);
    const gguf_init_params metadata_params{true, nullptr};
    std::unique_ptr<gguf_context, decltype(&gguf_free)> metadata(
        gguf_init_from_file_ptr(file.get(), metadata_params), &gguf_free);
    if (!metadata || _fseeki64(file.get(), 0, SEEK_SET) != 0) return 2;
    backend_guard backend;
    ggml_backend_dev_t device = ggml_backend_dev_by_name("CUDA0");
    if (!device || ggml_backend_dev_type(device) != GGML_BACKEND_DEVICE_TYPE_GPU) return 2;
    if (!memory_sample("before_load")) return 2;
    llama_model_params params = llama_model_default_params();
    params.n_gpu_layers = -1;
    params.split_mode = LLAMA_SPLIT_MODE_NONE;
    llama_model_tensor_buft_override overrides[2] = {};
    if (std::wcscmp(argv[2], L"override") == 0) {
        overrides[0].pattern = "^token_embd\\.weight$";
        overrides[0].buft = ggml_backend_dev_buffer_type(device);
        if (!overrides[0].buft) return 2;
        params.tensor_buft_overrides = overrides;
    }
    std::unique_ptr<llama_model, decltype(&llama_model_free)> model(
        llama_model_load_from_file_ptr(file.get(), params), &llama_model_free);
    if (!model) return 2;
    if (!memory_sample("after_load")) return 2;
    std::unordered_set<std::string> loaded;
    size_t host = 0, other = 0, invalid = 0;
    const auto &tensors = llama_internal_get_tensor_map(model.get());
    for (const auto &entry : tensors) {
        const ggml_tensor *tensor = entry.second;
        if (!tensor || !tensor->buffer) { ++invalid; continue; }
        loaded.insert(entry.first);
        const ggml_backend_buffer_t buffer = tensor->buffer;
        const ggml_backend_buffer_type_t type = ggml_backend_buffer_get_type(buffer);
        if (!type) { ++invalid; continue; }
        if (ggml_backend_buffer_is_host(buffer)) ++host;
        else if (ggml_backend_buft_get_device(type) != device) ++other;
        std::printf("%s\t%s\t%zu\n", entry.first.c_str(), ggml_backend_buffer_name(buffer), ggml_nbytes(tensor));
    }
    size_t missing = 0;
    const int64_t metadata_count = gguf_get_n_tensors(metadata.get());
    if (metadata_count <= 0) return 2;
    for (int64_t i = 0; i < metadata_count; ++i) {
        const char *name = gguf_get_tensor_name(metadata.get(), i);
        if (!name || loaded.find(name) == loaded.end()) ++missing;
    }
    std::printf("SUMMARY count=%zu metadata=%lld host=%zu other=%zu invalid=%zu missing=%zu\n",
                tensors.size(), static_cast<long long>(metadata_count), host, other, invalid, missing);
    if (tensors.empty() || host || other || invalid || missing) return 1;
    for (bool unified : {false, true}) {
        llama_context_params context_params = llama_context_default_params();
        context_params.n_ctx = 1001;
        context_params.n_seq_max = 3;
        context_params.n_batch = 128;
        context_params.n_ubatch = 64;
        context_params.kv_unified = unified;
        std::unique_ptr<llama_context, decltype(&llama_free)> context(
            llama_init_from_model(model.get(), context_params), &llama_free);
        if (!context) return 2;
        std::printf("CAPACITY layout=%s total=%u per_seq=%u sequences=%u\n",
                    unified ? "unified" : "partitioned", llama_n_ctx(context.get()),
                    llama_n_ctx_seq(context.get()), llama_n_seq_max(context.get()));
        if (!memory_sample(unified ? "unified_context" : "partitioned_context")) return 2;
        if (!check_sequence_state(context.get(), unified)) return 1;
        if (!check_sequence_limit(context.get(), unified)) return 1;
        if (!check_sequence_replay(context.get(), model.get(), unified)) return 1;
        if (!check_generated_replay(context.get(), model.get(), unified)) return 1;
        if (!memory_sample(unified ? "unified_replay" : "partitioned_replay")) return 2;
    }
    return 0;
}
