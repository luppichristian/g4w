#include "g4w/core.h"

#include <stddef.h>
#include <stdint.h>

g4w_status g4w_u64_add(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL) return G4W_INVALID_ARGUMENT;
    if (a > UINT64_MAX - b) return G4W_OVERFLOW;
    *out = a + b;
    return G4W_OK;
}

g4w_status g4w_u64_multiply(uint64_t a, uint64_t b, uint64_t *out)
{
    if (out == NULL) return G4W_INVALID_ARGUMENT;
    if (b != 0 && a > UINT64_MAX / b) return G4W_OVERFLOW;
    *out = a * b;
    return G4W_OK;
}

g4w_status g4w_span_slice(g4w_span input, uint64_t offset, uint64_t length,
                          g4w_span *out)
{
    g4w_span result;
    if (out == NULL || (input.data == NULL && input.size != 0))
        return G4W_INVALID_ARGUMENT;
    if (offset > input.size || length > input.size - offset || offset > SIZE_MAX)
        return G4W_OUT_OF_RANGE;
    result.data = input.data == NULL ? NULL : input.data + (size_t)offset;
    result.size = length;
    *out = result;
    return G4W_OK;
}
