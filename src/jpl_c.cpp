#include "jpl_c.h"
#include "astronomy.hpp"
#include <cstring>

struct jpl_context {
    jpl::ephemeris data;
    jpl::calculation_options options;
    std::unique_ptr<jpl::astronomy> engine;
    std::mutex mutex;
};

namespace {
thread_local std::string last_error;

/*----------------------------------------------------------------------*/
// Не пропускает исключения C++ через двоичный интерфейс C.
template<class action>
int guarded(jpl_context* context, action operation) {
    try {
        last_error.clear();
        if (!context) {
            throw std::invalid_argument("null context");
        }
        std::lock_guard<std::mutex> lock(context->mutex);
        operation(*context);
        return 0;
    } catch (const jpl::coverage_error& error) {
        last_error = error.what();
        return 2;
    } catch (const std::exception& error) {
        last_error = error.what();
        return 1;
    } catch (...) {
        last_error = "unknown error";
        return 1;
    }
}

/*----------------------------------------------------------------------*/
// Переносит имена из C ABI во временный список с проверкой указателей.
std::vector<std::string> copy_names(const char* const* names, size_t count) {
    std::vector<std::string> result;
    if (!names || count == 0 || count > JPL_STANDARD_BODY_COUNT) {
        throw std::invalid_argument("body list must contain 1..18 names");
    }
    result.reserve(count);
    for (size_t index = 0; index < count; ++index) {
        if (!names[index]) {
            throw std::invalid_argument("null body name");
        }
        result.emplace_back(names[index]);
    }
    return result;
}

// Публикует ответ только после успешного завершения всего расчёта.
void copy_coordinates(const jpl::coordinate_batch& objects, jpl_named_coordinates* output) {
    for (size_t index = 0; index < objects.size(); ++index) {
        const auto& value = objects[index].value;
        output[index] = {objects[index].name, {value.longitude, value.latitude,
            value.declination, value.speed, value.retrograde ? 1 : 0}};
    }
}

// Выделяет строку в том же модуле, который будет её освобождать.
void copy_json(const std::string& json, char** output) {
    auto buffer = std::make_unique<char[]>(json.size() + 1);
    std::memcpy(buffer.get(), json.c_str(), json.size() + 1);
    *output = buffer.release();
}
}

extern "C" {

// Возвращает номер двоичного контракта.
uint32_t JPL_CALL jpl_abi_version(void) {
    return JPL_ABI_VERSION;
}

// Создаёт отдельный набор данных и параметров расчёта.
jpl_context* JPL_CALL jpl_create(const jpl_options* options) {
    try {
        last_error.clear();
        auto context = std::make_unique<jpl_context>();
        if (options) {
            for (int flag : {options->light_time, options->solar_deflection,
                             options->aberration, options->nutation}) {
                if (flag != 0 && flag != 1) {
                    throw std::invalid_argument("options flags must be 0 or 1");
                }
            }
        }
        if (options) context->options = {options->light_time != 0, options->solar_deflection != 0,
            options->aberration != 0, options->nutation != 0, options->slow_step_minutes, options->fast_step_minutes};
        context->engine = std::make_unique<jpl::astronomy>(context->data, context->options);
        return context.release();
    } catch (const std::exception& error) {
        last_error = error.what();
        return nullptr;
    } catch (...) {
        last_error = "unknown error";
        return nullptr;
    }
}

// Освобождает данные и файловые дескрипторы контекста.
void JPL_CALL jpl_destroy(jpl_context* context) { delete context; }

// Подключает файл и сбрасывает кеши, зависящие от набора данных.
int JPL_CALL jpl_load(jpl_context* context, const char* path, uint64_t memory_limit) {
    return guarded(context, [&](jpl_context& value) {
        if (!path || memory_limit > std::numeric_limits<size_t>::max())
            throw std::invalid_argument("invalid file parameters");
        auto updated_data = value.data;
        updated_data.load(path, size_t(memory_limit));
        auto updated_engine = std::make_unique<jpl::astronomy>(updated_data, value.options);

        value.data = std::move(updated_data);
        value.engine = std::move(updated_engine);
    });
}

// Возвращает барицентрический вектор [x,y,z,vx,vy,vz].
int JPL_CALL jpl_state(jpl_context* context, int target, double epoch, double output[6]) {
    return guarded(context, [&](jpl_context& value) {
        if (!output) {
            throw std::invalid_argument("null output");
        }
        const auto state = value.data.state(target, epoch);
        std::copy(state.position.begin(), state.position.end(), output);
        std::copy(state.velocity.begin(), state.velocity.end(), output + 3);
    });
}

// Проверяет покрытие для всей цепочки центров.
int JPL_CALL jpl_require_coverage(jpl_context* context, int target, double start, double stop) {
    return guarded(context, [&](jpl_context& value) { value.data.require_coverage(target, start, stop); });
}

// Проверяет диапазон высокоуровневого расчёта, включая служебные эпохи.
int JPL_CALL jpl_require_calculation_coverage(jpl_context* context, int target, double start, double stop) {
    return guarded(context, [&](jpl_context& value) { value.engine->require_coverage(start, stop, target); });
}

// Выдаёт геоцентрические углы и скорость по долготе.
int JPL_CALL jpl_calculate(jpl_context* context, int target, double jd_tt, jpl_coordinates* output) {
    return guarded(context, [&](jpl_context& value) {
        if (!output) {
            throw std::invalid_argument("null output");
        }
        const auto result = value.engine->calculate(jd_tt, target);
        *output = {result.longitude, result.latitude, result.declination, result.speed, result.retrograde ? 1 : 0};
    });
}

/*----------------------------------------------------------------------*/
// Возвращает выбранные точки в порядке запроса, без частичного ответа.
int JPL_CALL jpl_calculate_selected(jpl_context* context, double jd_tt,
    const char* const* names, size_t count, jpl_named_coordinates* output, size_t capacity) {
    return guarded(context, [&](jpl_context& value) {
        if (!output || capacity < count) {
            throw std::invalid_argument("insufficient output capacity");
        }
        copy_coordinates(value.engine->calculate_selected(jd_tt, copy_names(names, count)), output);
    });
}

// Возвращает все штатные объекты в массив вызывающей стороны.
int JPL_CALL jpl_calculate_all(jpl_context* context, double jd_tt,
    jpl_named_coordinates* output, size_t capacity) {
    return guarded(context, [&](jpl_context& value) {
        if (!output || capacity < JPL_STANDARD_BODY_COUNT) {
            throw std::invalid_argument("insufficient output capacity");
        }
        copy_coordinates(value.engine->calculate_all(jd_tt), output);
    });
}

/*----------------------------------------------------------------------*/
// Возвращает JSON выборочного набора, выделенный внутри библиотеки.
int JPL_CALL jpl_calculate_selected_json(jpl_context* context, double jd_tt,
    const char* const* names, size_t count, char** output) {
    return guarded(context, [&](jpl_context& value) {
        if (!output || *output) {
            throw std::invalid_argument("JSON output must be a null pointer slot");
        }
        copy_json(value.engine->calculate_selected_json(jd_tt, copy_names(names, count)), output);
    });
}

// Возвращает JSON всех штатных объектов.
int JPL_CALL jpl_calculate_all_json(jpl_context* context, double jd_tt, char** output) {
    return guarded(context, [&](jpl_context& value) {
        if (!output || *output) {
            throw std::invalid_argument("JSON output must be a null pointer slot");
        }
        copy_json(value.engine->calculate_all_json(jd_tt), output);
    });
}

// Освобождает строку JSON в исходном аллокаторе; NULL допустим.
void JPL_CALL jpl_free_json(char* output) {
    delete[] output;
}

// Ошибка действительна до следующего вызова в том же потоке.
const char* JPL_CALL jpl_last_error(void) { return last_error.c_str(); }
const char* JPL_CALL jpl_orientation_model(void) { return jpl::orientation_model(); }

}
