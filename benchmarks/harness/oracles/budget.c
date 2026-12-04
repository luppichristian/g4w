#include "budget.h"
#include <limits.h>
int main(void)
{
    int value = 77;
    if (budget_apply(&value, 4, 5, 8) != 0 || value != 77) return 1;
    if (budget_apply(&value, 2, 5, 8) != 1 || value != 7) return 2;
    if (budget_apply(&value, INT_MAX, 1, INT_MAX) != 0 || value != 7) return 3;
    return 0;
}
