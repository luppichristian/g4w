#include "g4w/core.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

struct g4w_buffer {
    volatile LONG references;
    g4w_allocator allocator;
    size_t size;
};

static void *g4w_default_alloc(void *context, size_t size)
{
    (void)context;
    return malloc(size);
}

static void g4w_default_free(void *context, void *memory)
{
    (void)context;
    free(memory);
}

g4w_status g4w_buffer_copy(g4w_span input, const g4w_allocator *allocator,
                           g4w_buffer **out)
{
    g4w_allocator selected = {g4w_default_alloc, g4w_default_free, NULL};
    g4w_buffer *buffer;
    if (out == NULL || (input.data == NULL && input.size != 0))
        return G4W_INVALID_ARGUMENT;
    if (allocator != NULL) selected = *allocator;
    if (selected.allocate == NULL || selected.deallocate == NULL)
        return G4W_INVALID_ARGUMENT;
    if (input.size > SIZE_MAX - sizeof(*buffer)) return G4W_OVERFLOW;
    buffer = selected.allocate(selected.context, sizeof(*buffer) + (size_t)input.size);
    if (buffer == NULL) return G4W_NO_MEMORY;
    buffer->references = 1;
    buffer->allocator = selected;
    buffer->size = (size_t)input.size;
    if (buffer->size != 0) memcpy(buffer + 1, input.data, buffer->size);
    *out = buffer;
    return G4W_OK;
}

g4w_status g4w_buffer_retain(g4w_buffer *buffer)
{
    LONG observed;
    if (buffer == NULL) return G4W_INVALID_ARGUMENT;
    observed = InterlockedCompareExchange(&buffer->references, 0, 0);
    for (;;) {
        LONG previous;
        if (observed == LONG_MAX) return G4W_OVERFLOW;
        previous = InterlockedCompareExchange(&buffer->references, observed + 1, observed);
        if (previous == observed) return G4W_OK;
        observed = previous;
    }
}

void g4w_buffer_release(g4w_buffer *buffer)
{
    if (buffer != NULL && InterlockedDecrement(&buffer->references) == 0) {
        g4w_allocator allocator = buffer->allocator;
        allocator.deallocate(allocator.context, buffer);
    }
}

g4w_span g4w_buffer_view(const g4w_buffer *buffer)
{
    g4w_span result = {NULL, 0};
    if (buffer != NULL) {
        result.data = (const unsigned char *)(buffer + 1);
        result.size = (uint64_t)buffer->size;
    }
    return result;
}
