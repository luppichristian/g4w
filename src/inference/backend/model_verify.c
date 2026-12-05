#include "model_verify.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>

typedef struct g4w_hash {
    BCRYPT_HASH_HANDLE handle;
    unsigned char *object;
} g4w_hash;

static int g4w_hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static int g4w_parse_sha256(const char *text, unsigned char output[32])
{
    size_t i;
    if (text == NULL || strlen(text) != 64) return 0;
    for (i = 0; i < 32; ++i) {
        int high = g4w_hex_digit(text[2 * i]);
        int low = g4w_hex_digit(text[2 * i + 1]);
        if (high < 0 || low < 0) return 0;
        output[i] = (unsigned char)((high << 4) | low);
    }
    return 1;
}

static int g4w_hash_range(g4w_hash *hash, const unsigned char *data, DWORD size,
                          uint64_t position, uint64_t start, uint64_t length)
{
    const uint64_t finish = start + length;
    const uint64_t chunk_end = position + size;
    const uint64_t begin = position > start ? position : start;
    const uint64_t end = chunk_end < finish ? chunk_end : finish;
    if (begin >= end) return 1;
    return BCryptHashData(hash->handle, (PUCHAR)(data + (size_t)(begin - position)),
                          (ULONG)(end - begin), 0) >= 0;
}

static void g4w_hash_destroy(g4w_hash *hash)
{
    if (hash->handle != NULL) BCryptDestroyHash(hash->handle);
    free(hash->object);
}

g4w_model_verify_status g4w_verify_template(const char *data, size_t size,
                                             const char *sha256)
{
    BCRYPT_ALG_HANDLE algorithm = NULL;
    g4w_hash hash = {NULL, NULL};
    unsigned char expected[32], actual[32];
    DWORD object_size = 0, property_bytes = 0;
    size_t position = 0;
    g4w_model_verify_status status = G4W_MODEL_VERIFY_SYSTEM;
    if (data == NULL || size == 0 || !g4w_parse_sha256(sha256, expected))
        return G4W_MODEL_VERIFY_INVALID;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, (PUCHAR)&object_size,
                          sizeof(object_size), &property_bytes, 0) < 0 || object_size == 0)
        goto cleanup;
    hash.object = malloc(object_size);
    if (hash.object == NULL || BCryptCreateHash(algorithm, &hash.handle,
            hash.object, object_size, NULL, 0, 0) < 0) goto cleanup;
    while (position < size) {
        size_t remaining = size - position;
        ULONG chunk = remaining > 65536 ? 65536 : (ULONG)remaining;
        if (BCryptHashData(hash.handle, (PUCHAR)(data + position), chunk, 0) < 0) goto cleanup;
        position += chunk;
    }
    if (BCryptFinishHash(hash.handle, actual, sizeof(actual), 0) < 0) goto cleanup;
    status = memcmp(actual, expected, sizeof(actual)) == 0 ? G4W_MODEL_VERIFY_OK : G4W_MODEL_VERIFY_MISMATCH;
cleanup:
    g4w_hash_destroy(&hash);
    if (algorithm != NULL) BCryptCloseAlgorithmProvider(algorithm, 0);
    return status;
}

g4w_model_verify_status g4w_model_verify(const wchar_t *path,
                                         const g4w_model_manifest *manifest,
                                         FILE **out)
{
    HANDLE file = INVALID_HANDLE_VALUE;
    BCRYPT_ALG_HANDLE algorithm = NULL;
    g4w_hash hashes[3] = {{NULL, NULL}, {NULL, NULL}, {NULL, NULL}};
    unsigned char expected[3][32], actual[3][32];
    unsigned char *buffer = NULL;
    DWORD object_size = 0, property_bytes = 0, got;
    LARGE_INTEGER size, origin;
    uint64_t position = 0;
    g4w_model_verify_status status = G4W_MODEL_VERIFY_SYSTEM;
    FILE *stream;
    int fd = -1;
    size_t i;

    if (path == NULL || manifest == NULL || out == NULL ||
        manifest->file_size == 0 || manifest->file_size > INT64_MAX ||
        manifest->tokenizer_size == 0 || manifest->template_size == 0 ||
        manifest->tokenizer_offset > manifest->file_size ||
        manifest->tokenizer_size > manifest->file_size - manifest->tokenizer_offset ||
        manifest->template_offset > manifest->file_size ||
        manifest->template_size > manifest->file_size - manifest->template_offset ||
        !g4w_parse_sha256(manifest->model_sha256, expected[0]) ||
        !g4w_parse_sha256(manifest->tokenizer_sha256, expected[1]) ||
        !g4w_parse_sha256(manifest->template_sha256, expected[2]))
        return G4W_MODEL_VERIFY_INVALID;

    file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                       FILE_ATTRIBUTE_NORMAL | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE) return G4W_MODEL_VERIFY_IO;
    if (!GetFileSizeEx(file, &size)) { status = G4W_MODEL_VERIFY_IO; goto cleanup; }
    if ((uint64_t)size.QuadPart != manifest->file_size) { status = G4W_MODEL_VERIFY_MISMATCH; goto cleanup; }
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, NULL, 0) < 0 ||
        BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH, (PUCHAR)&object_size,
                          sizeof(object_size), &property_bytes, 0) < 0 || object_size == 0)
        goto cleanup;
    buffer = malloc(65536);
    if (buffer == NULL) goto cleanup;
    for (i = 0; i < 3; ++i) {
        hashes[i].object = malloc(object_size);
        if (hashes[i].object == NULL || BCryptCreateHash(algorithm, &hashes[i].handle,
                hashes[i].object, object_size, NULL, 0, 0) < 0) goto cleanup;
    }
    for (;;) {
        if (!ReadFile(file, buffer, 65536, &got, NULL)) { status = G4W_MODEL_VERIFY_IO; goto cleanup; }
        if (got == 0) break;
        if (position > manifest->file_size || got > manifest->file_size - position) {
            status = G4W_MODEL_VERIFY_MISMATCH; goto cleanup;
        }
        if (BCryptHashData(hashes[0].handle, buffer, got, 0) < 0 ||
            !g4w_hash_range(&hashes[1], buffer, got, position, manifest->tokenizer_offset, manifest->tokenizer_size) ||
            !g4w_hash_range(&hashes[2], buffer, got, position, manifest->template_offset, manifest->template_size))
            goto cleanup;
        position += got;
    }
    if (position != manifest->file_size) { status = G4W_MODEL_VERIFY_MISMATCH; goto cleanup; }
    for (i = 0; i < 3; ++i) {
        if (BCryptFinishHash(hashes[i].handle, actual[i], sizeof(actual[i]), 0) < 0) goto cleanup;
        if (memcmp(actual[i], expected[i], sizeof(actual[i])) != 0) { status = G4W_MODEL_VERIFY_MISMATCH; goto cleanup; }
    }
    origin.QuadPart = 0;
    if (!SetFilePointerEx(file, origin, NULL, FILE_BEGIN)) { status = G4W_MODEL_VERIFY_IO; goto cleanup; }
    fd = _open_osfhandle((intptr_t)file, _O_RDONLY | _O_BINARY);
    if (fd < 0) goto cleanup;
    file = INVALID_HANDLE_VALUE; /* descriptor owns the handle */
    stream = _fdopen(fd, "rb");
    if (stream == NULL) { _close(fd); goto cleanup; }
    *out = stream;
    status = G4W_MODEL_VERIFY_OK;

cleanup:
    free(buffer);
    g4w_hash_destroy(&hashes[0]);
    g4w_hash_destroy(&hashes[1]);
    g4w_hash_destroy(&hashes[2]);
    if (algorithm != NULL) BCryptCloseAlgorithmProvider(algorithm, 0);
    if (file != INVALID_HANDLE_VALUE) CloseHandle(file);
    return status;
}
