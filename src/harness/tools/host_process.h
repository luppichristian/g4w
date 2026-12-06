#pragma once
#include <stdint.h>
#include <wchar.h>
#include "g4w/core.h"

/* A host process has the current user's ordinary access; this is not a sandbox.
   Strings and callback context are borrowed for the synchronous call. The
   command line is copied before Windows can modify it. timeout_ms is bounded;
   cancelled, when supplied, must be safe to call from the calling thread. */
typedef struct g4w_host_options {
    const wchar_t *application;
    const wchar_t *command_line;
    const wchar_t *working_directory;
    uint32_t timeout_ms;
    int (*cancelled)(void *context);
    void *cancel_context;
} g4w_host_options;
typedef enum g4w_host_outcome {
    G4W_HOST_EXITED,
    G4W_HOST_TIMED_OUT,
    G4W_HOST_CANCELLED
} g4w_host_outcome;
/* Output merges stdout and stderr, is NUL-terminated, and is owned by result.
   output_size counts bytes, excluding that terminator; embedded NULs are valid.
   truncated means additional bytes were drained but not retained. Initialize
   the result to zero before first use and destroy it before reusing it. On
   error the result is zeroed and native_error reports the Windows error when
   available. Cancellation is polled; cancellation and timeout terminate the
   owned process job, not arbitrary unrelated processes. */
typedef struct g4w_host_result {
    g4w_host_outcome outcome;
    uint32_t exit_code;
    uint32_t native_error;
    char *output;
    size_t output_size;
    int truncated;
} g4w_host_result;
g4w_status g4w_host_run(const g4w_host_options *options, g4w_host_result *result);
void g4w_host_result_destroy(g4w_host_result *result);
