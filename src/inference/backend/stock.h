#pragma once

#include <stddef.h>
#include <stdint.h>
#include <wchar.h>

typedef struct g4w_stock_model g4w_stock_model;
typedef enum g4w_stock_status {
    G4W_STOCK_OK,
    G4W_STOCK_INVALID,
    G4W_STOCK_VERIFY_FAILED,
    G4W_STOCK_BACKEND_FAILED,
    G4W_STOCK_CAPACITY,
    G4W_STOCK_INCOMPLETE,
    G4W_STOCK_BUSY
} g4w_stock_status;

/* Experimental T04 adapter for pinned llama.cpp plus the tracked Qwen
   compatibility patch: accept trusted fixed fixture strings only;
   tokenization interprets special tokens in input. A single caller owns the
   backend lifetime and invokes all operations on one thread. Open verifies the pinned model and
   keeps its read-only file handle until close. This does not qualify tensor
   placement. The publisher template is hash-verified and selected explicitly;
   the different embedded template is also checked as model metadata. Only
   tested plain system/user messages are supported; tool messages are not
   available. Strings are NUL-terminated UTF-8. */
g4w_stock_status g4w_stock_open(const wchar_t *path, g4w_stock_model **out);
g4w_stock_status g4w_stock_render(g4w_stock_model *model, const char *system,
                                   const char *user, char *out, size_t capacity,
                                   size_t *written);
g4w_stock_status g4w_stock_tokenize(g4w_stock_model *model, const char *bytes,
                                     size_t length, int32_t *out, size_t capacity,
                                     size_t *written);
/* Greedy output for one isolated fixture, at most 16 new tokens and 1024 total
   context tokens. Output is bytes, not NUL terminated. G4W_STOCK_INCOMPLETE
   indicates the fixture's token limit was reached; its partial bytes and count
   are returned. On other failures output contents are unspecified and
   *written is unchanged. */
g4w_stock_status g4w_stock_generate(g4w_stock_model *model, const int32_t *tokens,
                                     size_t count, char *out, size_t capacity,
                                     size_t *written);
void g4w_stock_close(g4w_stock_model *model);
