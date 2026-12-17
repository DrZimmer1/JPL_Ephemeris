#pragma once
#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32)
# if defined(JPL_BUILD_SHARED)
#  define JPL_API __declspec(dllexport)
# else
#  define JPL_API __declspec(dllimport)
# endif
#else
# define JPL_API __attribute__((visibility("default")))
#endif

#if defined(_WIN32)
# define JPL_CALL __cdecl
#else
# define JPL_CALL
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*----------------------------------------------------------------------*/
/* Непрозрачный контекст, единицы измерения и коды ошибок описаны в docs. */
typedef struct jpl_context jpl_context;
typedef struct jpl_options {
    int light_time, solar_deflection, aberration, nutation;
    double slow_step_minutes, fast_step_minutes;
} jpl_options;
typedef struct jpl_coordinates {
    double longitude, latitude, declination, speed;
    int retrograde;
} jpl_coordinates;

/*----------------------------------------------------------------------*/
/* Пакетный ответ: имя из каталога, координаты в исходных единицах. */
#define JPL_STANDARD_BODY_COUNT 18
typedef struct jpl_named_coordinates {
    const char* name;
    jpl_coordinates value;
} jpl_named_coordinates;

/* Версия ABI и именованные коды результата. */
#define JPL_ABI_VERSION 1
enum jpl_status { JPL_OK = 0, JPL_ERROR = 1, JPL_NO_COVERAGE = 2 };
JPL_API uint32_t JPL_CALL jpl_abi_version(void);
JPL_API jpl_context* JPL_CALL jpl_create(const jpl_options* options);
JPL_API void JPL_CALL jpl_destroy(jpl_context* context);
JPL_API int JPL_CALL jpl_load(jpl_context* context, const char* path, uint64_t memory_limit);
JPL_API int JPL_CALL jpl_state(jpl_context* context, int target, double epoch, double output[6]);
JPL_API int JPL_CALL jpl_require_coverage(jpl_context* context, int target, double start, double stop);
JPL_API int JPL_CALL jpl_require_calculation_coverage(jpl_context* context, int target, double start_jd_tt, double stop_jd_tt);
JPL_API int JPL_CALL jpl_calculate(jpl_context* context, int target, double jd_tt, jpl_coordinates* output);
/* Память массива принадлежит вызывающей стороне; при ошибке не изменяется. */
JPL_API int JPL_CALL jpl_calculate_selected(jpl_context* context, double jd_tt,
    const char* const* names, size_t count, jpl_named_coordinates* output, size_t capacity);
JPL_API int JPL_CALL jpl_calculate_all(jpl_context* context, double jd_tt,
    jpl_named_coordinates* output, size_t capacity);
/* Передать *output == NULL; строку освобождать только через jpl_free_json. */
JPL_API int JPL_CALL jpl_calculate_selected_json(jpl_context* context, double jd_tt,
    const char* const* names, size_t count, char** output);
JPL_API int JPL_CALL jpl_calculate_all_json(jpl_context* context, double jd_tt, char** output);
JPL_API void JPL_CALL jpl_free_json(char* output);
JPL_API const char* JPL_CALL jpl_last_error(void);
JPL_API const char* JPL_CALL jpl_orientation_model(void);

#ifdef __cplusplus
}
#endif
