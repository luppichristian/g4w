#include "model_verify.h"
#include "qwen_manifest.h"

#include <stdio.h>

int wmain(int argc, wchar_t **argv)
{
    FILE *model = NULL;
    g4w_model_verify_status status;
    if (argc != 2) {
        fwprintf(stderr, L"usage: g4w_model_preflight MODEL.gguf\n");
        return 2;
    }
    status = g4w_model_verify(argv[1], &g4w_qwen_provisional_manifest, &model);
    if (status != G4W_MODEL_VERIFY_OK) {
        fprintf(stderr, "model verification failed (status %d)\n", (int)status);
        return 1;
    }
    if (fclose(model) != 0) return 1;
    puts("verified provisional model, tokenizer metadata, and embedded template bytes");
    return 0;
}
