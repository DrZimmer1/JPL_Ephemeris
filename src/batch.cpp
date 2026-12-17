#include "astronomy.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

namespace jpl {
namespace {
struct body_entry {
    const char* name;
    int target;
};

constexpr body_entry STANDARD_BODIES[] = {
    {"sun", 10}, {"moon", 301}, {"mercury", 199}, {"venus", 299},
    {"mars", 4}, {"jupiter", 5}, {"saturn", 6}, {"uranus", 7},
    {"neptune", 8}, {"pluto", 9}, {"chiron", 20002060},
    {"mean_node", MEAN_NODE}, {"true_node", TRUE_NODE},
    {"mean_lilith", MEAN_LILITH}, {"true_lilith", TRUE_LILITH},
    {"interpolated_lilith", INTERPOLATED_LILITH},
    {"mean_south_node", MEAN_SOUTH_NODE}, {"true_south_node", TRUE_SOUTH_NODE},
};
static_assert(sizeof(STANDARD_BODIES) / sizeof(body_entry) == STANDARD_BODY_COUNT);

/*----------------------------------------------------------------------*/
// Ищет стандартное имя без зависимости от текущей локали процесса.
const body_entry& find_body(const std::string& name) {
    std::string normalized = name;
    for (char& letter : normalized) {
        if (letter >= 'A' && letter <= 'Z') {
            letter = char(letter - 'A' + 'a');
        }
    }
    for (const auto& body : STANDARD_BODIES) {
        if (normalized == body.name) {
            return body;
        }
    }
    throw std::invalid_argument("unknown body: " + name);
}
}

/*----------------------------------------------------------------------*/
// Проверяет весь запрос до вычислений и возвращает только выбранные точки.
coordinate_batch astronomy::calculate_selected(double jd_tt,
                                               const std::vector<std::string>& names) const {
    std::vector<const body_entry*> requested;
    coordinate_batch result;

    if (names.empty() || names.size() > STANDARD_BODY_COUNT) {
        throw std::invalid_argument("body list must contain 1..18 names");
    }
    requested.reserve(names.size());
    result.reserve(names.size());

    /*----------------------------------------------------------------------*/
    // Нормализация, проверка имён и повторов.
    for (const auto& name : names) {
        const auto& body = find_body(name);
        if (std::find(requested.begin(), requested.end(), &body) != requested.end()) {
            throw std::invalid_argument("duplicate body: " + name);
        }
        requested.push_back(&body);
    }

    /*----------------------------------------------------------------------*/
    // Предварительная проверка охватывает только нужные объекты.
    for (const auto* body : requested) {
        require_coverage(jd_tt, jd_tt, body->target);
    }
    for (const auto* body : requested) {
        result.push_back({body->name, calculate(jd_tt, body->target)});
    }
    return result;
}

/*----------------------------------------------------------------------*/
// Рассчитывает полный штатный каталог в том же контексте.
coordinate_batch astronomy::calculate_all(double jd_tt) const {
    std::vector<std::string> names;
    names.reserve(STANDARD_BODY_COUNT);
    for (const auto& body : STANDARD_BODIES) {
        names.emplace_back(body.name);
    }
    return calculate_selected(jd_tt, names);
}

/*----------------------------------------------------------------------*/
// Формирует JSON с точностью round-trip double и неизменной десятичной точкой.
std::string coordinates_to_json(const coordinate_batch& objects) {
    std::ostringstream output;
    bool first = true;
    output.imbue(std::locale::classic());
    output << std::setprecision(std::numeric_limits<double>::max_digits10) << '{';

    for (const auto& object : objects) {
        const auto& value = object.value;
        if (!std::isfinite(value.longitude) || !std::isfinite(value.latitude) ||
            !std::isfinite(value.declination) || !std::isfinite(value.speed)) {
            throw std::runtime_error("nonfinite coordinates");
        }
        if (!first) {
            output << ',';
        }
        first = false;
        // Имена поступают из каталога, а не из пользовательского ввода.
        output << '"' << find_body(object.name ? object.name : "").name << "\":{";
        output << "\"longitude\":" << value.longitude
               << ",\"latitude\":" << value.latitude
               << ",\"declination\":" << value.declination
               << ",\"speed\":" << value.speed
               << ",\"retrograde\":" << (value.retrograde ? "true" : "false") << '}';
    }
    output << '}';
    return output.str();
}

// Возвращает JSON выбранных точек без промежуточного вызова из приложения.
std::string astronomy::calculate_selected_json(double jd_tt,
                                               const std::vector<std::string>& names) const {
    return coordinates_to_json(calculate_selected(jd_tt, names));
}

// Возвращает JSON полного каталога.
std::string astronomy::calculate_all_json(double jd_tt) const {
    return coordinates_to_json(calculate_all(jd_tt));
}
} // namespace jpl
