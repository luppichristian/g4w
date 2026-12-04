#pragma once
/* Return 1 and store the new usage, or return 0 and preserve *usage. */
int budget_apply(int *usage, int left, int right, int limit);
