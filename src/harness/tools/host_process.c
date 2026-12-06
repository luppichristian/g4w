#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "host_process.h"

#define G4W_HOST_OUTPUT_LIMIT (1024u * 1024u)

typedef struct g4w_host_reader {
    HANDLE pipe;
    char *data;
    size_t size;
    int truncated;
    DWORD error;
    volatile LONG references;
} g4w_host_reader;

static void g4w_host_reader_release(g4w_host_reader *reader)
{
    if (reader && InterlockedDecrement(&reader->references) == 0) {
        free(reader->data);
        free(reader);
    }
}

static DWORD WINAPI g4w_host_read_output(LPVOID context)
{
    g4w_host_reader *reader = context;
    char buffer[8192];
    DWORD count;
    for (;;) {
        if (!ReadFile(reader->pipe, buffer, sizeof(buffer), &count, NULL)) {
            DWORD error = GetLastError();
            if (error != ERROR_BROKEN_PIPE && error != ERROR_OPERATION_ABORTED) reader->error = error;
            break;
        }
        if (!count) break;
        {
            size_t remaining = G4W_HOST_OUTPUT_LIMIT - reader->size;
            size_t keep = count < remaining ? count : remaining;
            memcpy(reader->data + reader->size, buffer, keep);
            reader->size += keep;
            if (keep != count) reader->truncated = 1;
        }
    }
    reader->data[reader->size] = 0;
    CloseHandle(reader->pipe);
    g4w_host_reader_release(reader);
    return 0;
}

void g4w_host_result_destroy(g4w_host_result *result)
{
    if (result) { free(result->output); memset(result, 0, sizeof(*result)); }
}

g4w_status g4w_host_run(const g4w_host_options *options, g4w_host_result *result)
{
    SECURITY_ATTRIBUTES security = {sizeof(security), NULL, TRUE};
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits = {0};
    STARTUPINFOEXW startup = {0};
    PROCESS_INFORMATION process = {0};
    HANDLE read_pipe = NULL, write_pipe = NULL, input = INVALID_HANDLE_VALUE, job = NULL, reader_thread = NULL;
    HANDLE inherited[2];
    g4w_host_reader *reader = NULL;
    wchar_t *command = NULL;
    SIZE_T attributes_size = 0;
    ULONGLONG start;
    DWORD error = ERROR_SUCCESS, exit_code = 0;
    int attributes_initialized = 0, assigned = 0;
    g4w_status status = G4W_SYSTEM_ERROR;
    if (!result) return G4W_INVALID_ARGUMENT;
    memset(result, 0, sizeof(*result));
    if (!options || !options->application || !options->command_line || !options->working_directory || !options->timeout_ms)
        return G4W_INVALID_ARGUMENT;
    {
        size_t length = wcslen(options->command_line);
        if (length >= 32767) return G4W_OUT_OF_RANGE;
        command = malloc((length + 1) * sizeof(*command));
        reader = calloc(1, sizeof(*reader));
        if (reader) { reader->references = 1; reader->data = malloc(G4W_HOST_OUTPUT_LIMIT + 1u); }
        if (!command || !reader || !reader->data) { status = G4W_NO_MEMORY; goto cleanup; }
        memcpy(command, options->command_line, (length + 1) * sizeof(*command));
    }
    if (!CreatePipe(&read_pipe, &write_pipe, &security, 0) ||
        !SetHandleInformation(read_pipe, HANDLE_FLAG_INHERIT, 0)) { error = GetLastError(); goto cleanup; }
    input = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &security, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (input == INVALID_HANDLE_VALUE) { error = GetLastError(); goto cleanup; }
    job = CreateJobObjectW(NULL, NULL);
    limits.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!job || !SetInformationJobObject(job, JobObjectExtendedLimitInformation, &limits, sizeof(limits))) { error = GetLastError(); goto cleanup; }
    InitializeProcThreadAttributeList(NULL, 1, 0, &attributes_size);
    if (!attributes_size) { error = GetLastError(); goto cleanup; }
    startup.lpAttributeList = malloc(attributes_size);
    if (!startup.lpAttributeList) { status = G4W_NO_MEMORY; goto cleanup; }
    if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &attributes_size)) { error = GetLastError(); goto cleanup; }
    attributes_initialized = 1;
    inherited[0] = write_pipe; inherited[1] = input;
    if (!UpdateProcThreadAttribute(startup.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   inherited, sizeof(inherited), NULL, NULL)) { error = GetLastError(); goto cleanup; }
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = input;
    startup.StartupInfo.hStdOutput = write_pipe;
    startup.StartupInfo.hStdError = write_pipe;
    if (!CreateProcessW(options->application, command, NULL, NULL, TRUE,
                        CREATE_SUSPENDED | CREATE_NO_WINDOW | EXTENDED_STARTUPINFO_PRESENT,
                        NULL, options->working_directory, &startup.StartupInfo, &process)) { error = GetLastError(); goto cleanup; }
    if (!AssignProcessToJobObject(job, process.hProcess)) { error = GetLastError(); goto cleanup; }
    assigned = 1;
    CloseHandle(write_pipe); write_pipe = NULL;
    reader->pipe = read_pipe;
    InterlockedIncrement(&reader->references);
    reader_thread = CreateThread(NULL, 0, g4w_host_read_output, reader, 0, NULL);
    if (!reader_thread) { error = GetLastError(); g4w_host_reader_release(reader); goto cleanup; }
    read_pipe = NULL; /* The reader owns this handle from here. */
    if (ResumeThread(process.hThread) == (DWORD)-1) { error = GetLastError(); goto cleanup; }
    start = GetTickCount64();
    for (;;) {
        DWORD wait = WaitForSingleObject(process.hProcess, 25);
        if (wait == WAIT_OBJECT_0) { result->outcome = G4W_HOST_EXITED; break; }
        if (wait != WAIT_TIMEOUT) { error = GetLastError(); goto cleanup; }
        if (options->cancelled && options->cancelled(options->cancel_context)) { result->outcome = G4W_HOST_CANCELLED; break; }
        if (GetTickCount64() - start >= options->timeout_ms) { result->outcome = G4W_HOST_TIMED_OUT; break; }
    }
    if (result->outcome == G4W_HOST_EXITED && !GetExitCodeProcess(process.hProcess, &exit_code)) { error = GetLastError(); goto cleanup; }
    result->exit_code = exit_code;
    if (!TerminateJobObject(job, 1)) { error = GetLastError(); goto cleanup; }
    if (WaitForSingleObject(process.hProcess, 5000) != WAIT_OBJECT_0) { error = ERROR_TIMEOUT; goto cleanup; }
    if (WaitForSingleObject(reader_thread, 5000) != WAIT_OBJECT_0) { error = ERROR_TIMEOUT; goto cleanup; }
    if (reader->error) { error = reader->error; goto cleanup; }
    result->output = reader->data; reader->data = NULL;
    result->output_size = reader->size;
    result->truncated = reader->truncated;
    status = G4W_OK;
cleanup:
    if (process.hProcess && status != G4W_OK) {
        if (assigned) TerminateJobObject(job, 1); else TerminateProcess(process.hProcess, 1);
        WaitForSingleObject(process.hProcess, 5000);
    }
    if (write_pipe) CloseHandle(write_pipe);
    if (job) CloseHandle(job);
    if (reader_thread) {
        if (WaitForSingleObject(reader_thread, 5000) != WAIT_OBJECT_0) {
            CancelSynchronousIo(reader_thread);
            WaitForSingleObject(reader_thread, 5000);
        }
        CloseHandle(reader_thread);
    }
    if (read_pipe) CloseHandle(read_pipe);
    if (input != INVALID_HANDLE_VALUE) CloseHandle(input);
    if (process.hThread) CloseHandle(process.hThread);
    if (process.hProcess) CloseHandle(process.hProcess);
    if (attributes_initialized) DeleteProcThreadAttributeList(startup.lpAttributeList);
    free(startup.lpAttributeList); free(command); g4w_host_reader_release(reader);
    if (status != G4W_OK) { memset(result, 0, sizeof(*result)); result->native_error = error; }
    return status;
}
