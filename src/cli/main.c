#include "g4w/bootstrap.h"

#include <stdio.h>

int main(void)
{
    const int harness = g4w_harness_bootstrap();
    const int inference = g4w_inference_bootstrap();
    printf("g4w bootstrap: harness=%d inference=%d\n", harness, inference);
    return harness == 1 && inference == 1 ? 0 : 1;
}
