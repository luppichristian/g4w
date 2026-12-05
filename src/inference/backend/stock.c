#include "stock.h"
#include "model_verify.h"
#include "qwen_manifest.h"
#include "qwen_template.h"

#include <llama.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct g4w_stock_model {
    FILE *file;
    struct llama_model *model;
};

static volatile LONG g4w_stock_active;

g4w_stock_status g4w_stock_open(const wchar_t *path, g4w_stock_model **out)
{
    g4w_stock_model *stock;
    struct llama_model_params params;
    FILE *file = NULL;
    if (path == NULL || out == NULL) return G4W_STOCK_INVALID;
    if (InterlockedCompareExchange(&g4w_stock_active, 1, 0) != 0) return G4W_STOCK_BUSY;
    if (g4w_verify_template(g4w_qwen_reference_template, g4w_qwen_reference_template_size,
            "cd8e9439f0570856fd70470bf8889ebd8b5d1107207f67a5efb46e342330527f") != G4W_MODEL_VERIFY_OK) {
        InterlockedExchange(&g4w_stock_active, 0);
        return G4W_STOCK_VERIFY_FAILED;
    }
    if (g4w_model_verify(path, &g4w_qwen_provisional_manifest, &file) != G4W_MODEL_VERIFY_OK) {
        InterlockedExchange(&g4w_stock_active, 0);
        return G4W_STOCK_VERIFY_FAILED;
    }
    stock = calloc(1, sizeof(*stock));
    if (stock == NULL) {
        fclose(file);
        InterlockedExchange(&g4w_stock_active, 0);
        return G4W_STOCK_BACKEND_FAILED;
    }
    stock->file = file;
    llama_backend_init();
    if (!llama_supports_gpu_offload()) { g4w_stock_close(stock); return G4W_STOCK_BACKEND_FAILED; }
    params = llama_model_default_params();
    params.n_gpu_layers = -1;
    params.split_mode = LLAMA_SPLIT_MODE_NONE;
    params.main_gpu = 0;
    stock->model = llama_model_load_from_file_ptr(file, params);
    if (stock->model == NULL) { g4w_stock_close(stock); return G4W_STOCK_BACKEND_FAILED; }
    {
        const struct llama_vocab *vocab = llama_model_get_vocab(stock->model);
        llama_token literal[4];
        int32_t count = llama_tokenize(vocab, "</s>", 4, literal, 4, false, true);
        if (count != 3 || literal[0] != 522 || literal[1] != 82 || literal[2] != 29 ||
            llama_vocab_is_eog(vocab, 128247) || !llama_vocab_is_eog(vocab, 151645)) {
            g4w_stock_close(stock);
            return G4W_STOCK_VERIFY_FAILED;
        }
    }
    *out = stock;
    return G4W_STOCK_OK;
}

g4w_stock_status g4w_stock_render(g4w_stock_model *model, const char *system,
                                   const char *user, char *out, size_t capacity,
                                   size_t *written)
{
    struct llama_chat_message messages[2];
    int32_t result;
    if (model == NULL || system == NULL || user == NULL || out == NULL ||
        written == NULL || capacity > INT32_MAX) return G4W_STOCK_INVALID;
    messages[0].role = "system"; messages[0].content = system;
    messages[1].role = "user"; messages[1].content = user;
    result = llama_chat_apply_template(g4w_qwen_reference_template, messages, 2, true, out, (int32_t)capacity);
    if (result < 0) return G4W_STOCK_BACKEND_FAILED;
    if ((size_t)result > capacity) return G4W_STOCK_CAPACITY;
    *written = (size_t)result;
    return G4W_STOCK_OK;
}

g4w_stock_status g4w_stock_tokenize(g4w_stock_model *model, const char *bytes,
                                     size_t length, int32_t *out, size_t capacity,
                                     size_t *written)
{
    int32_t result;
    if (model == NULL || bytes == NULL || out == NULL || written == NULL ||
        length > INT32_MAX || capacity > INT32_MAX) return G4W_STOCK_INVALID;
    result = llama_tokenize(llama_model_get_vocab(model->model), bytes, (int32_t)length,
                            out, (int32_t)capacity, false, true);
    if (result == INT32_MIN) return G4W_STOCK_BACKEND_FAILED;
    if (result < 0) return G4W_STOCK_CAPACITY;
    *written = (size_t)result;
    return G4W_STOCK_OK;
}

static int g4w_stock_batch(struct llama_batch_ext *batch, const int32_t *tokens,
                            size_t count, int32_t start)
{
    size_t i;
    llama_batch_ext_clear(batch);
    for (i = 0; i < count; ++i) {
        int32_t index = llama_batch_ext_add_token(batch, 0, tokens[i]);
        llama_pos position = start + (int32_t)i;
        if (index < 0 || !llama_batch_ext_set_pos(batch, index, &position)) return 0;
    }
    return llama_batch_ext_set_output_logits(batch, (int32_t)count - 1, true);
}

g4w_stock_status g4w_stock_generate(g4w_stock_model *model, const int32_t *tokens,
                                     size_t count, char *out, size_t capacity,
                                     size_t *written)
{
    struct llama_context_params params;
    struct llama_context *context = NULL;
    struct llama_batch_ext *batch = NULL;
    struct llama_sampler *sampler = NULL;
    const struct llama_vocab *vocab;
    g4w_stock_status status = G4W_STOCK_BACKEND_FAILED;
    size_t total = 0, i;
    int ended = 0;
    int32_t position;
    if (model == NULL || tokens == NULL || out == NULL || written == NULL ||
        count == 0 || count > 512) return G4W_STOCK_INVALID;
    vocab = llama_model_get_vocab(model->model);
    params = llama_context_default_params();
    params.n_ctx = 1024; params.n_batch = 512; params.n_ubatch = 512;
    params.n_threads = 4; params.n_threads_batch = 4;
    context = llama_init_from_model(model->model, params);
    if (context == NULL) goto cleanup;
    batch = llama_batch_ext_init(context);
    sampler = llama_sampler_init_greedy();
    if (batch == NULL || sampler == NULL || !g4w_stock_batch(batch, tokens, count, 0)) goto cleanup;
    position = (int32_t)count;
    for (i = 0; i < 16; ++i) {
        int32_t token;
        char piece[512];
        int32_t length;
        if (llama_process(context, LLAMA_PROCESS_TYPE_DECODE, batch) != 0) goto cleanup;
        token = llama_sampler_sample(sampler, context, -1);
        if (llama_vocab_is_eog(vocab, token)) { ended = 1; break; }
        length = llama_token_to_piece(vocab, token, piece, (int32_t)sizeof(piece), 0, false);
        if (length < 0) { status = G4W_STOCK_CAPACITY; goto cleanup; }
        if ((size_t)length > capacity - total) { status = G4W_STOCK_CAPACITY; goto cleanup; }
        memcpy(out + total, piece, (size_t)length);
        total += (size_t)length;
        if (!g4w_stock_batch(batch, &token, 1, position++)) goto cleanup;
    }
    *written = total;
    status = ended ? G4W_STOCK_OK : G4W_STOCK_INCOMPLETE;
cleanup:
    if (sampler != NULL) llama_sampler_free(sampler);
    if (batch != NULL) llama_batch_ext_free(batch);
    if (context != NULL) llama_free(context);
    return status;
}

void g4w_stock_close(g4w_stock_model *model)
{
    if (model != NULL) {
        if (model->model != NULL) llama_model_free(model->model);
        if (model->file != NULL) fclose(model->file);
        llama_backend_free();
        InterlockedExchange(&g4w_stock_active, 0);
        free(model);
    }
}
