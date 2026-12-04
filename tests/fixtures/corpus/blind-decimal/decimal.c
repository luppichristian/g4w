#include "decimal.h"
int decimal_parse(const char *text, int *out)
{
    int result = 0;
    while (*text) {
        result = result * 10 + (*text++ - '0');
    }
    *out = result;
    return 1;
}
