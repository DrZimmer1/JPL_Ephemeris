#include "jpl_c.h"
#include <stdio.h>

/*----------------------------------------------------------------------*/
/* Вызывает выборочный и полный JSON API с корректным владением строкой. */
int main(int argc, char** argv) {
    const char* names[] = {"venus", "moon", "true_node"};
    const double jd_tt = 2448778.920812315;
    jpl_context* context = NULL;
    char* json = NULL;
    int status = JPL_ERROR;

    if (argc != 3) {
        return 1;
    }
    context = jpl_create(NULL);
    if (!context) {
        return 2;
    }
    if (jpl_load(context, argv[1], 0) == JPL_OK) {
        status = jpl_calculate_selected_json(context, jd_tt, names, 3, &json);
    }
    if (status == JPL_OK) {
        puts(json);
        jpl_free_json(json);
        json = NULL;
        status = jpl_load(context, argv[2], 0);
        if (status == JPL_OK) {
            status = jpl_calculate_all_json(context, jd_tt, &json);
        }
    }
    if (status == JPL_OK) {
        puts(json);
    } else {
        fprintf(stderr, "%s\n", jpl_last_error());
    }
    jpl_free_json(json);
    jpl_destroy(context);
    return status;
}
