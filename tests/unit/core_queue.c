#include "g4w/core.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>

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

typedef struct producer_context {
    g4w_queue *queue;
    g4w_cancel *cancel;
    HANDLE started;
    g4w_status result;
    int *item;
} producer_context;

static DWORD WINAPI producer(void *argument)
{
    producer_context *context = argument;
    SetEvent(context->started);
    context->result = g4w_queue_push(context->queue, context->item, context->cancel);
    return 0;
}

int main(void)
{
    g4w_queue *queue = NULL;
    g4w_cancel *cancel = NULL;
    producer_context context;
    HANDLE thread;
    int first = 1, second = 2;
    void *result = NULL;
    uint64_t before, after;
    const g4w_allocator failing = {fail_alloc, no_free, NULL};
    CHECK(g4w_clock_milliseconds(&before) == G4W_OK);
    CHECK(g4w_clock_milliseconds(&after) == G4W_OK && after >= before);
    CHECK(g4w_queue_create(1, &failing, &queue) == G4W_NO_MEMORY && queue == NULL);
    CHECK(g4w_cancel_create(&failing, &cancel) == G4W_NO_MEMORY && cancel == NULL);
    CHECK(g4w_queue_create(1, NULL, &queue) == G4W_OK);
    CHECK(g4w_cancel_create(NULL, &cancel) == G4W_OK);
    CHECK(g4w_queue_push(queue, &first, NULL) == G4W_OK);
    context.queue = queue;
    context.cancel = cancel;
    context.started = CreateEventW(NULL, TRUE, FALSE, NULL);
    context.item = &second;
    CHECK(context.started != NULL);
    thread = CreateThread(NULL, 0, producer, &context, 0, NULL);
    CHECK(thread != NULL);
    CHECK(WaitForSingleObject(context.started, 5000) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(thread, 50) == WAIT_TIMEOUT);
    g4w_cancel_signal(cancel);
    CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CHECK(context.result == G4W_CANCELLED);
    CloseHandle(thread);
    CHECK(g4w_queue_pop(queue, &result, cancel) == G4W_CANCELLED && result == NULL);
    CHECK(g4w_queue_pop(queue, &result, NULL) == G4W_OK && result == &first);
    CHECK(g4w_queue_push(queue, &first, NULL) == G4W_OK);
    ResetEvent(context.started);
    context.cancel = NULL;
    thread = CreateThread(NULL, 0, producer, &context, 0, NULL);
    CHECK(thread != NULL);
    CHECK(WaitForSingleObject(context.started, 5000) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(thread, 50) == WAIT_TIMEOUT);
    g4w_queue_close(queue);
    CHECK(WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0);
    CHECK(context.result == G4W_CLOSED);
    CHECK(g4w_queue_pop(queue, &result, NULL) == G4W_OK && result == &first);
    CHECK(g4w_queue_pop(queue, &result, NULL) == G4W_CLOSED);
    CloseHandle(thread);
    CloseHandle(context.started);
    g4w_cancel_destroy(cancel);
    g4w_queue_destroy(queue);
    return 0;
}
