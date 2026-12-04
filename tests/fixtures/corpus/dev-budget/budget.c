#include "budget.h"

int budget_apply(int *usage, int left, int right, int limit)
{
    if (left < 0 || right < 0 || left > limit || right > limit) return 0;
    *usage = left + right;
    return 1;
}
