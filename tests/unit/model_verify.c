#include "model_verify.h"
#include "qwen_template.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

int main(void)
{
    wchar_t temporary[MAX_PATH], path[MAX_PATH];
    const char contents[] = "abcTOKENIZER-xyzTEMPLATE!";
    g4w_model_manifest manifest = {
        25, 3, 13, 16, 9,
        "d0504b177d5772e16aca2f5998de0aaaf93478c064902e9dcdd3ad50849487c7",
        "6d2e50284d4ede5109898f8349c7032547c4473a648054fde99cb4d33f5500e2",
        "3320fbb79337adc11290716c2834274fb87952506b8e97d99f764b93949d7440"
    };
    FILE *verified = NULL;
    HANDLE writer;
    DWORD written;
    CHECK(g4w_verify_template("abc", 3, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == G4W_MODEL_VERIFY_OK);
    CHECK(g4w_verify_template("abc", 3, "0000000000000000000000000000000000000000000000000000000000000000") == G4W_MODEL_VERIFY_MISMATCH);
    CHECK(g4w_verify_template(NULL, 3, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == G4W_MODEL_VERIFY_INVALID);
    CHECK(g4w_verify_template(g4w_qwen_reference_template, g4w_qwen_reference_template_size,
          "cd8e9439f0570856fd70470bf8889ebd8b5d1107207f67a5efb46e342330527f") == G4W_MODEL_VERIFY_OK);
    CHECK(GetTempPathW(MAX_PATH, temporary) != 0);
    CHECK(GetTempFileNameW(temporary, L"g4w", 0, path) != 0);
    writer = CreateFileW(path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, NULL);
    CHECK(writer != INVALID_HANDLE_VALUE);
    CHECK(WriteFile(writer, contents, 25, &written, NULL) && written == 25);
    CloseHandle(writer);

    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_OK);
    CHECK(verified != NULL && fgetc(verified) == 'a');
    writer = CreateFileW(path, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(writer == INVALID_HANDLE_VALUE);
    CHECK(fclose(verified) == 0);
    verified = NULL;
    manifest.tokenizer_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_MISMATCH && verified == NULL);
    manifest.tokenizer_sha256 = "6d2e50284d4ede5109898f8349c7032547c4473a648054fde99cb4d33f5500e2";
    manifest.template_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_MISMATCH && verified == NULL);
    manifest.template_sha256 = "3320fbb79337adc11290716c2834274fb87952506b8e97d99f764b93949d7440";
    manifest.model_sha256 = "0000000000000000000000000000000000000000000000000000000000000000";
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_MISMATCH && verified == NULL);
    manifest.model_sha256 = "d0504b177d5772e16aca2f5998de0aaaf93478c064902e9dcdd3ad50849487c7";
    manifest.file_size = 24;
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_INVALID && verified == NULL);
    manifest.file_size = 26;
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_MISMATCH && verified == NULL);
    manifest.file_size = 25;
    manifest.template_offset = UINT64_MAX;
    CHECK(g4w_model_verify(path, &manifest, &verified) == G4W_MODEL_VERIFY_INVALID && verified == NULL);
    CHECK(DeleteFileW(path));
    CHECK(g4w_model_verify(path, &manifest, &verified) != G4W_MODEL_VERIFY_OK);
    return 0;
}
