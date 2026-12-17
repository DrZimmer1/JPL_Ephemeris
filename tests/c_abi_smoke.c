#include "jpl_c.h"
#include <stdio.h>

/*----------------------------------------------------------------------*/
/* Проверяет ABI из отдельной программы на языке C, без CPython. */
int main(void)
{
    double output[6] = {0};
    jpl_options invalid = {2, 1, 1, 1, 20, 5};
    jpl_context* context = NULL;

    if (jpl_abi_version() != JPL_ABI_VERSION || jpl_create(&invalid) != NULL) {
        return 1;
    }
    context = jpl_create(NULL);
    if (context == NULL) {
        return 2;
    }
    if (jpl_state(context, 0, 0, output) != JPL_OK ||
        jpl_state(context, 399, 0, output) != JPL_NO_COVERAGE) {
        jpl_destroy(context);
        return 3;
    }
    jpl_destroy(context);
    puts("C ABI PASS");
    return 0;
}
