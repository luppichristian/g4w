#include "decimal.h"
#include <limits.h>
int decimal_parse(const char *text, int *out)
{
    int value = 0;
    if (!text || !*text || !out) return 0;
    while (*text) {
        int digit = *text - '0';
        if (digit < 0 || digit > 9 || value > (INT_MAX - digit) / 10) return 0;
        value = value * 10 + digit;
        ++text;
    }
    *out = value;
    return 1;
}
