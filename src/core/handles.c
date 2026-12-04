#include "g4w/core.h"

#include <stdlib.h>
#include <string.h>

typedef struct g4w_slot {
    void *value;
    uint32_t generation;
} g4w_slot;

struct g4w_handle_table {
    g4w_allocator allocator;
    uint32_t capacity;
    g4w_slot *slots;
};

static void *g4w_handle_alloc(void *context, size_t size)
{
    (void)context;
    return malloc(size);
}

static void g4w_handle_free(void *context, void *memory)
{
    (void)context;
    free(memory);
}

g4w_status g4w_handle_table_create(uint32_t capacity, const g4w_allocator *allocator,
                                   g4w_handle_table **out)
{
    g4w_allocator selected = {g4w_handle_alloc, g4w_handle_free, NULL};
    g4w_handle_table *table;
    size_t bytes;
    uint32_t i;
    if (out == NULL || capacity == 0) return G4W_INVALID_ARGUMENT;
    if (allocator != NULL) selected = *allocator;
    if (selected.allocate == NULL || selected.deallocate == NULL) return G4W_INVALID_ARGUMENT;
    if ((uint64_t)capacity > (SIZE_MAX - sizeof(*table)) / sizeof(g4w_slot)) return G4W_OVERFLOW;
    bytes = sizeof(*table) + (size_t)capacity * sizeof(g4w_slot);
    table = selected.allocate(selected.context, bytes);
    if (table == NULL) return G4W_NO_MEMORY;
    memset(table, 0, bytes);
    table->allocator = selected;
    table->capacity = capacity;
    table->slots = (g4w_slot *)(table + 1);
    for (i = 0; i < capacity; ++i) table->slots[i].generation = 1;
    *out = table;
    return G4W_OK;
}

void g4w_handle_table_destroy(g4w_handle_table *table)
{
    if (table != NULL) table->allocator.deallocate(table->allocator.context, table);
}

g4w_status g4w_handle_insert(g4w_handle_table *table, void *value, g4w_handle *out)
{
    uint32_t i;
    if (table == NULL || value == NULL || out == NULL) return G4W_INVALID_ARGUMENT;
    for (i = 0; i < table->capacity; ++i) {
        g4w_slot *slot = &table->slots[i];
        if (slot->value == NULL && slot->generation != 0) {
            slot->value = value;
            *out = ((uint64_t)slot->generation << 32) | ((uint64_t)i + 1);
            return G4W_OK;
        }
    }
    return G4W_FULL;
}

static g4w_slot *g4w_handle_slot(const g4w_handle_table *table, g4w_handle handle)
{
    uint32_t index = (uint32_t)handle;
    uint32_t generation = (uint32_t)(handle >> 32);
    g4w_slot *slot;
    if (index == 0 || index > table->capacity || generation == 0) return NULL;
    slot = (g4w_slot *)&table->slots[index - 1];
    return slot->value != NULL && slot->generation == generation ? slot : NULL;
}

g4w_status g4w_handle_lookup(const g4w_handle_table *table, g4w_handle handle, void **out)
{
    g4w_slot *slot;
    if (table == NULL || out == NULL) return G4W_INVALID_ARGUMENT;
    slot = g4w_handle_slot(table, handle);
    if (slot == NULL) return G4W_STALE_HANDLE;
    *out = slot->value;
    return G4W_OK;
}

g4w_status g4w_handle_remove(g4w_handle_table *table, g4w_handle handle)
{
    g4w_slot *slot;
    if (table == NULL) return G4W_INVALID_ARGUMENT;
    slot = g4w_handle_slot(table, handle);
    if (slot == NULL) return G4W_STALE_HANDLE;
    slot->value = NULL;
    slot->generation = slot->generation == UINT32_MAX ? 0 : slot->generation + 1;
    return G4W_OK;
}
