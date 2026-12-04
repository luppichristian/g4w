#include "decimal.h"
int main(void)
{
    int value = 41;
    if (decimal_parse("1x", &value) != 0 || value != 41) return 1;
    if (decimal_parse("2147483648", &value) != 0 || value != 41) return 2;
    if (decimal_parse("42", &value) != 1 || value != 42) return 3;
    return 0;
}
