#include "model_verify.h"
#include "qwen_manifest.h"

#include <llama.h>
#include <stdint.h>
#include <stdio.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
    goto cleanup; \
} } while (0)

/* Derive a disposable vocabulary-only GGUF from the verified model metadata.
   No tensor bytes are copied. The one metadata change declares </s> as EOS. */
int wmain(int argc, wchar_t **argv)
{
    const uint64_t metadata_end = UINT64_C(5934224);
    const uint64_t eos_offset = UINT64_C(5931411);
    const uint32_t declared_eos = 128247;
    unsigned char buffer[8192];
    FILE *source = NULL, *fixture = NULL;
    struct llama_model *model = NULL;
    const struct llama_vocab *vocab;
    struct llama_model_params params;
    llama_token tokens[4];
    uint64_t position = 0;
    int backend_initialized = 0, result = 1;
    CHECK(argc == 2);
    CHECK(g4w_model_verify(argv[1], &g4w_qwen_provisional_manifest, &source) == G4W_MODEL_VERIFY_OK);
    CHECK(tmpfile_s(&fixture) == 0 && fixture != NULL);
    while (position < metadata_end) {
        size_t count = (size_t)((metadata_end - position) < sizeof(buffer) ?
                                (metadata_end - position) : sizeof(buffer));
        size_t i;
        CHECK(fread(buffer, 1, count, source) == count);
        for (i = 0; i < count; ++i) {
            uint64_t offset = position + i;
            if (offset >= 8 && offset < 16) buffer[i] = 0; /* zero tensors */
            if (offset >= eos_offset && offset < eos_offset + 4)
                buffer[i] = (unsigned char)(declared_eos >> (8 * (offset - eos_offset)));
        }
        CHECK(fwrite(buffer, 1, count, fixture) == count);
        position += count;
    }
    while (position % 32 != 0) { CHECK(fputc(0, fixture) != EOF); ++position; }
    CHECK(fflush(fixture) == 0 && _fseeki64(fixture, 0, SEEK_SET) == 0);
    llama_backend_init();
    backend_initialized = 1;
    params = llama_model_default_params();
    params.vocab_only = true;
    params.load_mode = LLAMA_LOAD_MODE_NONE;
    model = llama_model_load_from_file_ptr(fixture, params);
    CHECK(model != NULL);
    vocab = llama_model_get_vocab(model);
    CHECK(llama_vocab_is_eog(vocab, (llama_token)declared_eos));
    CHECK(llama_tokenize(vocab, "</s>", 4, tokens, 4, false, true) == 1 && tokens[0] == (llama_token)declared_eos);
    result = 0;
cleanup:
    if (model != NULL) llama_model_free(model);
    if (backend_initialized) llama_backend_free();
    if (fixture != NULL) fclose(fixture);
    if (source != NULL) fclose(source);
    return result;
}
