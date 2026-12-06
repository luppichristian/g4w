#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "host_process.h"

/* A narrow bridge for the offline evaluation recorder; not a sandbox. */
int wmain(int argc, wchar_t **argv)
{
    wchar_t *end;
    unsigned long timeout;
    HANDLE output;
    DWORD written = 0;
    g4w_host_options options = {0};
    g4w_host_result result = {0};
    g4w_status status;
    if (argc != 6) return 2;
    timeout = wcstoul(argv[4], &end, 10);
    if (!timeout || *end) return 2;
    output = CreateFileW(argv[5], GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (output == INVALID_HANDLE_VALUE) return 3;
    options.application = argv[1]; options.command_line = argv[2];
    options.working_directory = argv[3]; options.timeout_ms = (uint32_t)timeout;
    status = g4w_host_run(&options, &result);
    if (result.output_size && (!WriteFile(output, result.output, (DWORD)result.output_size, &written, NULL) || written != result.output_size)) {
        CloseHandle(output); g4w_host_result_destroy(&result); return 4;
    }
    if (!CloseHandle(output)) { g4w_host_result_destroy(&result); return 4; }
    printf("{\"status\":%d,\"native_error\":%u,\"outcome\":%d,\"exit_code\":%u,\"output_bytes\":%zu,\"truncated\":%d}\n",
           (int)status, result.native_error, (int)result.outcome, result.exit_code, result.output_size, result.truncated);
    g4w_host_result_destroy(&result);
    return 0;
}
