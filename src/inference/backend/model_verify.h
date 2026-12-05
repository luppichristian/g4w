#pragma once

#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

/* Byte offsets cover the GGUF's serialized tokenizer entries and the raw
   template string, respectively. All sizes and offsets are bytes. */
typedef struct g4w_model_manifest {
    uint64_t file_size;
    uint64_t tokenizer_offset;
    uint64_t tokenizer_size;
    uint64_t template_offset;
    uint64_t template_size;
    const char *model_sha256;
    const char *tokenizer_sha256;
    const char *template_sha256;
} g4w_model_manifest;

typedef enum g4w_model_verify_status {
    G4W_MODEL_VERIFY_OK,
    G4W_MODEL_VERIFY_INVALID,
    G4W_MODEL_VERIFY_IO,
    G4W_MODEL_VERIFY_MISMATCH,
    G4W_MODEL_VERIFY_SYSTEM
} g4w_model_verify_status;

/* Hash an explicit UTF-8 template before backend initialization. */
g4w_model_verify_status g4w_verify_template(const char *data, size_t size,
                                             const char *sha256);

/* Opens with Windows sharing that denies writes and deletion, hashes the full
   file and both manifest ranges, and rewinds the same handle. Success transfers
   one FILE* to the caller, which must fclose it after the backend is finished
   reading. On failure, *out is unchanged. No backend state is touched. */
g4w_model_verify_status g4w_model_verify(const wchar_t *path,
                                         const g4w_model_manifest *manifest,
                                         FILE **out);
