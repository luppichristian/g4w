#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "host_process.h"

static int failures;
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #x); ++failures; } } while (0)
static int cancel_now(void *context) { (void)context; return 1; }
typedef struct descendant_check { const wchar_t *file; HANDLE process; } descendant_check;
static int cancel_on_descendant(void *context)
{
    descendant_check *check = context;
    char text[32] = {0}; DWORD count = 0;
    HANDLE file = CreateFileW(check->file, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    if (ReadFile(file, text, sizeof(text) - 1, &count, NULL) && count) {
        unsigned long pid = strtoul(text, NULL, 10);
        if (pid) check->process = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)pid);
    }
    CloseHandle(file);
    return check->process != NULL;
}

int wmain(int argc, wchar_t **argv)
{
    wchar_t self[512], command[2048], cwd[512], fixture_build[512];
    wchar_t pid_file[512];
    char expected[2048];
    descendant_check descendant = {0};
    g4w_host_options options = {0};
    g4w_host_result result = {0};
    if (argc > 1 && wcscmp(argv[1], L"--child") == 0) {
        DWORD length = GetCurrentDirectoryW(512, cwd);
        if (!length || length >= 512) return 2;
        printf("working-directory=%ls\n", cwd);
        fprintf(stderr, "stderr-marker\n");
        return 7;
    }
    if (argc > 1 && wcscmp(argv[1], L"--wait") == 0) { Sleep(60000); return 0; }
    if (argc > 1 && wcscmp(argv[1], L"--flood") == 0) {
        char data[4096]; DWORD written; unsigned i;
        memset(data, 'x', sizeof(data));
        for (i = 0; i < 257; ++i)
            if (!WriteFile(GetStdHandle(STD_OUTPUT_HANDLE), data, sizeof(data), &written, NULL) || written != sizeof(data)) return 6;
        return 0;
    }
    if (argc == 3 && wcscmp(argv[1], L"--tree") == 0) {
        STARTUPINFOW startup = {0}; PROCESS_INFORMATION process = {0}; HANDLE file;
        char text[32]; DWORD written; int length;
        if (!GetModuleFileNameW(NULL, self, 512) || swprintf_s(command, 2048, L"\"%ls\" --wait", self) < 0) return 3;
        startup.cb = sizeof(startup);
        if (!CreateProcessW(self, command, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &startup, &process)) return 4;
        file = CreateFileW(argv[2], GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        length = sprintf_s(text, sizeof(text), "%lu", process.dwProcessId);
        if (file == INVALID_HANDLE_VALUE || length <= 0 || !WriteFile(file, text, (DWORD)length, &written, NULL) || written != (DWORD)length) {
            if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
            TerminateProcess(process.hProcess, 1); CloseHandle(process.hThread); CloseHandle(process.hProcess); return 5;
        }
        CloseHandle(file); CloseHandle(process.hThread); CloseHandle(process.hProcess); Sleep(60000); return 0;
    }
    if (argc != 5 || !GetModuleFileNameW(NULL, self, 512)) return 2;
    if (!WideCharToMultiByte(CP_ACP, 0, argv[1], -1, expected, sizeof(expected), NULL, NULL)) return 2;
    { char *p; for (p = expected; *p; ++p) if (*p == '/') *p = '\\'; }
    if (swprintf_s(command, 2048, L"\"%ls\" --child", self) < 0) return 2;
    options.application = self;
    options.command_line = command;
    options.working_directory = argv[1];
    options.timeout_ms = 5000;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    CHECK(result.outcome == G4W_HOST_EXITED);
    CHECK(result.exit_code == 7);
    CHECK(result.output != NULL && strstr(result.output, "working-directory=") != NULL);
    CHECK(result.output != NULL && strstr(result.output, expected) != NULL);
    CHECK(result.output != NULL && strstr(result.output, "stderr-marker") != NULL);
    g4w_host_result_destroy(&result);
    options.application = L"C:\\g4w-no-such-executable-9d79.exe";
    options.command_line = L"g4w-no-such-executable-9d79.exe";
    CHECK(g4w_host_run(&options, &result) == G4W_SYSTEM_ERROR);
    g4w_host_result_destroy(&result);
    options.application = self;
    if (swprintf_s(command, 2048, L"\"%ls\" --wait", self) < 0) return 2;
    options.command_line = command;
    options.timeout_ms = 100;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    CHECK(result.outcome == G4W_HOST_TIMED_OUT);
    g4w_host_result_destroy(&result);
    options.timeout_ms = 5000;
    options.cancelled = cancel_now;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    CHECK(result.outcome == G4W_HOST_CANCELLED);
    g4w_host_result_destroy(&result);
    if (!GetTempFileNameW(argv[1], L"g4w", 0, pid_file)) return 2;
    if (swprintf_s(command, 2048, L"\"%ls\" --tree \"%ls\"", self, pid_file) < 0) return 2;
    descendant.file = pid_file;
    options.cancelled = cancel_on_descendant;
    options.cancel_context = &descendant;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    CHECK(result.outcome == G4W_HOST_CANCELLED);
    CHECK(descendant.process != NULL);
    if (descendant.process) { CHECK(WaitForSingleObject(descendant.process, 5000) == WAIT_OBJECT_0); CloseHandle(descendant.process); }
    CHECK(DeleteFileW(pid_file));
    g4w_host_result_destroy(&result);
    options.cancelled = NULL;
    options.cancel_context = NULL;
    if (swprintf_s(command, 2048, L"\"%ls\" --flood", self) < 0) return 2;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    CHECK(result.outcome == G4W_HOST_EXITED && result.exit_code == 0);
    CHECK(result.output_size == 1024u * 1024u && result.truncated);
    g4w_host_result_destroy(&result);
    if (swprintf_s(fixture_build, 512, L"%ls/host-build-fixture", argv[1]) < 0) return 2;
    options.application = argv[2]; options.timeout_ms = 60000;
    if (swprintf_s(command, 2048, L"\"%ls\" -S \"%ls\" -B \"%ls\" -G \"Visual Studio 17 2022\" -A x64 -T v143,version=14.42.34433 -DCMAKE_SYSTEM_VERSION=10.0.22621.0", argv[2], argv[4], fixture_build) < 0) return 2;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    if (result.outcome != G4W_HOST_EXITED || result.exit_code != 0) fprintf(stderr, "configure: %s\n", result.output ? result.output : "<no output>");
    CHECK(result.outcome == G4W_HOST_EXITED && result.exit_code == 0);
    g4w_host_result_destroy(&result);
    if (swprintf_s(command, 2048, L"\"%ls\" --build \"%ls\" --config Release", argv[2], fixture_build) < 0) return 2;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    if (result.outcome != G4W_HOST_EXITED || result.exit_code != 0) fprintf(stderr, "build: %s\n", result.output ? result.output : "<no output>");
    CHECK(result.outcome == G4W_HOST_EXITED && result.exit_code == 0);
    g4w_host_result_destroy(&result);
    options.application = argv[3];
    if (swprintf_s(command, 2048, L"\"%ls\" --test-dir \"%ls\" -C Release --output-on-failure --no-tests=error", argv[3], fixture_build) < 0) return 2;
    CHECK(g4w_host_run(&options, &result) == G4W_OK);
    if (result.outcome != G4W_HOST_EXITED || result.exit_code != 0) fprintf(stderr, "ctest: %s\n", result.output ? result.output : "<no output>");
    CHECK(result.outcome == G4W_HOST_EXITED && result.exit_code == 0);
    CHECK(result.output && strstr(result.output, "100% tests passed") != NULL);
    g4w_host_result_destroy(&result);
    return failures ? 1 : 0;
}
