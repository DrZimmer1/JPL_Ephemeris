#include "jpl_c.h"
#include <stdio.h>

/*----------------------------------------------------------------------*/
/* Штатные идентификаторы и их имена в Python/PHP. */
static const struct body_info {
    const char* name;
    int target;
} BODIES[] = {
    {"sun", 10}, {"moon", 301}, {"mercury", 199}, {"venus", 299},
    {"mars", 4}, {"jupiter", 5}, {"saturn", 6}, {"uranus", 7},
    {"neptune", 8}, {"pluto", 9}, {"chiron", 20002060},
    {"mean_node", -1}, {"true_node", -2}, {"mean_lilith", -3},
    {"true_lilith", -4}, {"interpolated_lilith", -5},
    {"mean_south_node", -6}, {"true_south_node", -7}
};

/*----------------------------------------------------------------------*/
/* Проверяет результат C ABI; сообщение принадлежит текущему потоку. */
static int report_status(int status)
{
    if (status != JPL_OK) {
        fprintf(stderr, "%s\n", jpl_last_error());
    }
    return status;
}

/*----------------------------------------------------------------------*/
/* Выводит все координаты в TSV, освобождая контекст при любой ошибке. */
int main(int argc, char** argv)
{
    const double jd_tt = 2451545.0;
    jpl_context* context = NULL;
    jpl_coordinates result = {0};
    int status = JPL_OK;
    size_t index = 0;

    if (argc != 3) {
        fprintf(stderr, "Usage: full_c PLANETS_BSP CHIRON_BSP\n");
        return 2;
    }
    context = jpl_create(NULL);
    if (context == NULL) {
        return report_status(JPL_ERROR);
    }
    status = jpl_load(context, argv[1], 0);
    if (status == JPL_OK) {
        status = jpl_load(context, argv[2], 0);
    }
    if (status == JPL_OK) {
        puts("body\tlongitude\tlatitude\tdeclination\tspeed\tretrograde");
    }

    /*----------------------------------------------------------------------*/
    /* Вычисления прекращаются при первой ошибке покрытия или формата. */
    for (index = 0; status == JPL_OK && index < sizeof(BODIES) / sizeof(BODIES[0]); ++index) {
        status = jpl_require_calculation_coverage(context, BODIES[index].target, jd_tt, jd_tt);
        if (status == JPL_OK) {
            status = jpl_calculate(context, BODIES[index].target, jd_tt, &result);
        }
        if (status == JPL_OK) {
            printf("%s\t%.17g\t%.17g\t%.17g\t%.17g\t%d\n", BODIES[index].name,
                   result.longitude, result.latitude, result.declination, result.speed, result.retrograde);
        }
    }
    report_status(status);
    jpl_destroy(context);
    return status;
}
