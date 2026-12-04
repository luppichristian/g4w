#include "g4w/core.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "check failed at line %d: %s\n", __LINE__, #condition); \
    return 1; \
} } while (0)

static void *fail_alloc(void *context, size_t size)
{
    (void)context;
    (void)size;
    return NULL;
}

static void no_free(void *context, void *memory)
{
    (void)context;
    (void)memory;
}

int main(void)
{
    uint64_t value = 99;
    const unsigned char bytes[] = {1, 2, 3, 4};
    g4w_span span = {bytes, sizeof(bytes)};
    g4w_span result = {0, 0};
    g4w_buffer *buffer = NULL;
    const g4w_allocator failing = {fail_alloc, no_free, NULL};
    unsigned char mutable_bytes[] = {7, 8};
    g4w_handle_table *table = NULL;
    g4w_handle first = 0, second = 0;
    void *resolved = NULL;
    int item = 42;

    CHECK(g4w_u64_add(UINT64_MAX, 1, &value) == G4W_OVERFLOW && value == 99);
    CHECK(g4w_u64_add(2, 3, &value) == G4W_OK && value == 5);
    CHECK(g4w_u64_multiply(UINT64_MAX, 2, &value) == G4W_OVERFLOW && value == 5);
    CHECK(g4w_u64_multiply(0, UINT64_MAX, &value) == G4W_OK && value == 0);
    CHECK(g4w_u64_add(1, 1, NULL) == G4W_INVALID_ARGUMENT);
    CHECK(g4w_span_slice(span, 1, 2, &result) == G4W_OK);
    CHECK(result.data == bytes + 1 && result.size == 2);
    CHECK(g4w_span_slice(span, 4, 0, &result) == G4W_OK && result.size == 0);
    CHECK(g4w_span_slice(span, UINT64_MAX, 1, &result) == G4W_OUT_OF_RANGE);
    CHECK(g4w_span_slice((g4w_span){NULL, 1}, 0, 1, &result) == G4W_INVALID_ARGUMENT);
    CHECK(g4w_span_slice((g4w_span){NULL, 0}, 0, 0, &result) == G4W_OK && result.data == NULL);
    CHECK(g4w_buffer_copy((g4w_span){mutable_bytes, 2}, &failing, &buffer) == G4W_NO_MEMORY);
    CHECK(buffer == NULL);
    CHECK(g4w_buffer_copy((g4w_span){mutable_bytes, 2}, NULL, &buffer) == G4W_OK);
    mutable_bytes[0] = 0;
    result = g4w_buffer_view(buffer);
    CHECK(result.size == 2 && result.data[0] == 7 && result.data[1] == 8);
    CHECK(g4w_buffer_retain(buffer) == G4W_OK);
    g4w_buffer_release(buffer);
    CHECK(g4w_buffer_view(buffer).data[0] == 7);
    g4w_buffer_release(buffer);
    CHECK(g4w_handle_table_create(1, &failing, &table) == G4W_NO_MEMORY);
    CHECK(table == NULL);
    CHECK(g4w_handle_table_create(1, NULL, &table) == G4W_OK);
    CHECK(g4w_handle_insert(table, &item, &first) == G4W_OK && first != 0);
    CHECK(g4w_handle_lookup(table, first, &resolved) == G4W_OK && resolved == &item);
    CHECK(g4w_handle_insert(table, &item, &second) == G4W_FULL);
    CHECK(g4w_handle_remove(table, first) == G4W_OK);
    CHECK(g4w_handle_lookup(table, first, &resolved) == G4W_STALE_HANDLE);
    CHECK(g4w_handle_insert(table, &item, &second) == G4W_OK && first != second);
    CHECK(g4w_handle_remove(table, first) == G4W_STALE_HANDLE);
    CHECK(g4w_handle_remove(table, second) == G4W_OK);
    g4w_handle_table_destroy(table);
    return 0;
}
