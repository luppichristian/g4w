#include "budget.h"
int budget_apply(int *usage, int left, int right, int limit)
{
    if (!usage || left < 0 || right < 0 || limit < 0 || left > limit || right > limit - left) return 0;
    *usage = left + right;
    return 1;
}
