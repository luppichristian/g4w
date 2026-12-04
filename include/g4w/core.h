#pragma once

#include <stdint.h>
#include <stddef.h>

typedef enum g4w_status {
    G4W_OK = 0,
    G4W_INVALID_ARGUMENT,
    G4W_OUT_OF_RANGE,
    G4W_OVERFLOW,
    G4W_NO_MEMORY,
    G4W_FULL,
    G4W_STALE_HANDLE,
    G4W_CANCELLED,
    G4W_CLOSED,
    G4W_SYSTEM_ERROR
} g4w_status;

/* A borrowed, immutable byte range. The owner keeps the storage alive. A null
   data pointer is valid only for an empty range. Sizes and offsets are bytes. */
typedef struct g4w_span {
    const unsigned char *data;
    uint64_t size;
} g4w_span;

/* On failure these functions leave their output unchanged. */
g4w_status g4w_u64_add(uint64_t a, uint64_t b, uint64_t *out);
g4w_status g4w_u64_multiply(uint64_t a, uint64_t b, uint64_t *out);
g4w_status g4w_span_slice(g4w_span input, uint64_t offset, uint64_t length,
                          g4w_span *out);

typedef struct g4w_allocator {
    void *(*allocate)(void *context, size_t size);
    void (*deallocate)(void *context, void *memory);
    void *context;
} g4w_allocator;

typedef struct g4w_buffer g4w_buffer;
/* Copy input into immutable storage. NULL allocator selects malloc/free; a
   supplied allocator and its context must remain valid until final release.
   A successful call returns one owned reference; failure leaves out intact. */
g4w_status g4w_buffer_copy(g4w_span input, const g4w_allocator *allocator,
                           g4w_buffer **out);
/* Retain/release are thread-safe. Retain and view require a live reference.
   A view is borrowed and valid only while its owner holds a reference. */
g4w_status g4w_buffer_retain(g4w_buffer *buffer);
void g4w_buffer_release(g4w_buffer *buffer);
g4w_span g4w_buffer_view(const g4w_buffer *buffer);

typedef uint64_t g4w_handle;
typedef struct g4w_handle_table g4w_handle_table;
/* Externally synchronized, fixed-capacity table; payloads are borrowed and
   never freed by the table. Allocator lifetime follows the buffer contract.
   A removed handle never becomes valid again, including generation wrap. */
g4w_status g4w_handle_table_create(uint32_t capacity, const g4w_allocator *allocator,
                                   g4w_handle_table **out);
void g4w_handle_table_destroy(g4w_handle_table *table);
g4w_status g4w_handle_insert(g4w_handle_table *table, void *value, g4w_handle *out);
g4w_status g4w_handle_lookup(const g4w_handle_table *table, g4w_handle handle, void **out);
g4w_status g4w_handle_remove(g4w_handle_table *table, g4w_handle handle);

typedef struct g4w_queue g4w_queue;
typedef struct g4w_cancel g4w_cancel;
/* Milliseconds since an unspecified monotonic system epoch; not wall time. */
g4w_status g4w_clock_milliseconds(uint64_t *out);
/* Cancellation is one-shot. Signals are thread-safe; destroy only after all
   calls using the token have returned. */
g4w_status g4w_cancel_create(const g4w_allocator *allocator, g4w_cancel **out);
void g4w_cancel_signal(g4w_cancel *cancel);
void g4w_cancel_destroy(g4w_cancel *cancel);
/* Queue entries are borrowed non-NULL pointers. Push/pop block without holding
   the queue lock. Cancellation before the operation's locked transition wins;
   close prevents new pushes, wakes waiters and allows queued entries to drain.
   After close, join all callers and drain entries before destroy. */
g4w_status g4w_queue_create(uint32_t capacity, const g4w_allocator *allocator, g4w_queue **out);
g4w_status g4w_queue_push(g4w_queue *queue, void *value, const g4w_cancel *cancel);
g4w_status g4w_queue_pop(g4w_queue *queue, void **out, const g4w_cancel *cancel);
void g4w_queue_close(g4w_queue *queue);
void g4w_queue_destroy(g4w_queue *queue);
