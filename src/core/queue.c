#include "g4w/core.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <limits.h>
#include <stdlib.h>

struct g4w_cancel {
    g4w_allocator allocator;
    HANDLE event;
};

struct g4w_queue {
    g4w_allocator allocator;
    CRITICAL_SECTION lock;
    HANDLE closed_event;
    HANDLE spaces;
    HANDLE items;
    void **entries;
    uint32_t capacity;
    uint32_t head;
    uint32_t tail;
    int closed;
};

static void *g4w_queue_alloc(void *context, size_t size)
{
    (void)context;
    return malloc(size);
}

static void g4w_queue_free(void *context, void *memory)
{
    (void)context;
    free(memory);
}

static g4w_status g4w_queue_allocator(const g4w_allocator *input, g4w_allocator *out)
{
    g4w_allocator selected = {g4w_queue_alloc, g4w_queue_free, NULL};
    if (input != NULL) selected = *input;
    if (selected.allocate == NULL || selected.deallocate == NULL) return G4W_INVALID_ARGUMENT;
    *out = selected;
    return G4W_OK;
}

g4w_status g4w_clock_milliseconds(uint64_t *out)
{
    if (out == NULL) return G4W_INVALID_ARGUMENT;
    *out = GetTickCount64();
    return G4W_OK;
}

g4w_status g4w_cancel_create(const g4w_allocator *allocator, g4w_cancel **out)
{
    g4w_allocator selected;
    g4w_cancel *token;
    if (out == NULL || g4w_queue_allocator(allocator, &selected) != G4W_OK) return G4W_INVALID_ARGUMENT;
    token = selected.allocate(selected.context, sizeof(*token));
    if (token == NULL) return G4W_NO_MEMORY;
    token->allocator = selected;
    token->event = CreateEventW(NULL, TRUE, FALSE, NULL);
    if (token->event == NULL) {
        selected.deallocate(selected.context, token);
        return G4W_SYSTEM_ERROR;
    }
    *out = token;
    return G4W_OK;
}

void g4w_cancel_signal(g4w_cancel *cancel)
{
    if (cancel != NULL) SetEvent(cancel->event);
}

void g4w_cancel_destroy(g4w_cancel *cancel)
{
    if (cancel != NULL) {
        g4w_allocator allocator = cancel->allocator;
        CloseHandle(cancel->event);
        allocator.deallocate(allocator.context, cancel);
    }
}

g4w_status g4w_queue_create(uint32_t capacity, const g4w_allocator *allocator, g4w_queue **out)
{
    g4w_allocator selected;
    g4w_queue *queue;
    size_t bytes;
    if (out == NULL || capacity == 0 || capacity > LONG_MAX ||
        g4w_queue_allocator(allocator, &selected) != G4W_OK) return G4W_INVALID_ARGUMENT;
    if ((uint64_t)capacity > (SIZE_MAX - sizeof(*queue)) / sizeof(void *)) return G4W_OVERFLOW;
    bytes = sizeof(*queue) + (size_t)capacity * sizeof(void *);
    queue = selected.allocate(selected.context, bytes);
    if (queue == NULL) return G4W_NO_MEMORY;
    queue->allocator = selected;
    queue->entries = (void **)(queue + 1);
    queue->capacity = capacity;
    queue->head = 0;
    queue->tail = 0;
    queue->closed = 0;
    queue->closed_event = CreateEventW(NULL, TRUE, FALSE, NULL);
    queue->spaces = CreateSemaphoreW(NULL, (LONG)capacity, (LONG)capacity, NULL);
    queue->items = CreateSemaphoreW(NULL, 0, (LONG)capacity, NULL);
    if (queue->closed_event == NULL || queue->spaces == NULL || queue->items == NULL) {
        if (queue->closed_event != NULL) CloseHandle(queue->closed_event);
        if (queue->spaces != NULL) CloseHandle(queue->spaces);
        if (queue->items != NULL) CloseHandle(queue->items);
        selected.deallocate(selected.context, queue);
        return G4W_SYSTEM_ERROR;
    }
    if (!InitializeCriticalSectionEx(&queue->lock, 0, 0)) {
        CloseHandle(queue->closed_event);
        CloseHandle(queue->spaces);
        CloseHandle(queue->items);
        selected.deallocate(selected.context, queue);
        return G4W_SYSTEM_ERROR;
    }
    *out = queue;
    return G4W_OK;
}

static g4w_status g4w_queue_wait(g4w_queue *queue, const g4w_cancel *cancel, int push)
{
    HANDLE handles[3];
    DWORD count = 0, index;
    DWORD cancel_index = MAXDWORD, closed_index = MAXDWORD, semaphore_index;
    if (cancel != NULL) {
        cancel_index = count;
        handles[count++] = cancel->event;
    }
    if (push) {
        closed_index = count;
        handles[count++] = queue->closed_event;
    }
    semaphore_index = count;
    handles[count++] = push ? queue->spaces : queue->items;
    if (!push) {
        closed_index = count;
        handles[count++] = queue->closed_event;
    }
    index = WaitForMultipleObjects(count, handles, FALSE, INFINITE);
    if (index == WAIT_FAILED) return G4W_SYSTEM_ERROR;
    index -= WAIT_OBJECT_0;
    if (index == cancel_index) return G4W_CANCELLED;
    if (index == closed_index) return G4W_CLOSED;
    return index == semaphore_index ? G4W_OK : G4W_SYSTEM_ERROR;
}

g4w_status g4w_queue_push(g4w_queue *queue, void *value, const g4w_cancel *cancel)
{
    g4w_status status;
    if (queue == NULL || value == NULL) return G4W_INVALID_ARGUMENT;
    status = g4w_queue_wait(queue, cancel, 1);
    if (status != G4W_OK) return status;
    EnterCriticalSection(&queue->lock);
    if (cancel != NULL && WaitForSingleObject(cancel->event, 0) == WAIT_OBJECT_0) status = G4W_CANCELLED;
    else if (queue->closed) status = G4W_CLOSED;
    if (status == G4W_OK) {
        queue->entries[queue->tail] = value;
        queue->tail = (queue->tail + 1) % queue->capacity;
        ReleaseSemaphore(queue->items, 1, NULL);
    } else ReleaseSemaphore(queue->spaces, 1, NULL);
    LeaveCriticalSection(&queue->lock);
    return status;
}

g4w_status g4w_queue_pop(g4w_queue *queue, void **out, const g4w_cancel *cancel)
{
    g4w_status status;
    if (queue == NULL || out == NULL) return G4W_INVALID_ARGUMENT;
    status = g4w_queue_wait(queue, cancel, 0);
    if (status != G4W_OK) return status;
    EnterCriticalSection(&queue->lock);
    if (cancel != NULL && WaitForSingleObject(cancel->event, 0) == WAIT_OBJECT_0) {
        status = G4W_CANCELLED;
        ReleaseSemaphore(queue->items, 1, NULL);
    } else {
        *out = queue->entries[queue->head];
        queue->head = (queue->head + 1) % queue->capacity;
        ReleaseSemaphore(queue->spaces, 1, NULL);
    }
    LeaveCriticalSection(&queue->lock);
    return status;
}

void g4w_queue_close(g4w_queue *queue)
{
    if (queue != NULL) {
        EnterCriticalSection(&queue->lock);
        queue->closed = 1;
        SetEvent(queue->closed_event);
        LeaveCriticalSection(&queue->lock);
    }
}

void g4w_queue_destroy(g4w_queue *queue)
{
    if (queue != NULL) {
        g4w_allocator allocator = queue->allocator;
        CloseHandle(queue->closed_event);
        CloseHandle(queue->spaces);
        CloseHandle(queue->items);
        DeleteCriticalSection(&queue->lock);
        allocator.deallocate(allocator.context, queue);
    }
}
