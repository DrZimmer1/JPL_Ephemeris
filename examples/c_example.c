#include "jpl_c.h"
#include <stdio.h>

/* Пример использования C ABI из самостоятельной программы. */
int main(int argc, char** argv)
{
    jpl_context* context = NULL;
    jpl_coordinates result = {0};
    int status = JPL_ERROR;

    if (argc != 2) {
        return 2;
    }
    context = jpl_create(NULL);
    if (context == NULL) {
        return 1;
    }
    status = jpl_load(context, argv[1], 0);
    if (status == JPL_OK) {
        status = jpl_calculate(context, 299, 2451545.0, &result);
    }
    if (status == JPL_OK) {
        printf("%.12f\n", result.longitude);
    } else {
        fprintf(stderr, "%s\n", jpl_last_error());
    }
    jpl_destroy(context);
    return status;
}
