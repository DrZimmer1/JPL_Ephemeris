#include "astronomy.hpp"
#ifdef JPL_USE_ERFA
#include <erfa.h>
#endif

namespace jpl {
namespace {

constexpr double PI = 3.1415926535897932384626433832795;
constexpr double RADIANS_PER_DEGREE = PI / 180;
constexpr double RADIANS_PER_ARCSEC = RADIANS_PER_DEGREE / 3600;
constexpr double SPEED_OF_LIGHT_KM_S = 299792.458; // км/с
constexpr double SOLAR_RADIUS_KM = 695700;       // км
constexpr double SOLAR_GRAVITY_KM = 2.95325008;  // 2 GM/c², км
constexpr double LUNAR_GRAVITY_KM3_S2 = 403503.2355022598; // GM Земли + Луны, км³/с²
constexpr double J2000 = 2451545;
constexpr double APOGEE_MARGIN_DAYS = 66;
constexpr double SOLAR_COEFFICIENTS[][4] = {
#include "solar_mass.inc"
};
#ifndef JPL_USE_ERFA
constexpr double NUTATION_TERMS[][11] = {
#include "nutation_terms.inc"
};
#endif

struct orientation {
    double gamma, phi, psi, obliquity, delta_psi, delta_epsilon;
};

/*----------------------------------------------------------------------*/
// Базовые операции с углами; долгота всегда в [0, 360).
double normalize(double angle) {
    const double value = std::fmod(angle, 360.0);
    return value < 0 ? value + 360 : value;
}

// Вычисляет кратчайшую знаковую разность долгот.
double angle_difference(double left, double right) {
    return normalize(left - right + 180) - 180;
}

// Поворачивает вектор вокруг оси X.
vector3 rotate_x(vector3 value, double angle) {
    const double cosine = std::cos(angle), sine = std::sin(angle);
    return {value[0], cosine * value[1] - sine * value[2], sine * value[1] + cosine * value[2]};
}

// Поворачивает вектор вокруг оси Z.
vector3 rotate_z(vector3 value, double angle) {
    const double cosine = std::cos(angle), sine = std::sin(angle);
    return {cosine * value[0] - sine * value[1], sine * value[0] + cosine * value[1], value[2]};
}

// Нормирует направление луча.
vector3 unit(vector3 value) {
    const double length = norm(value);
    if (!(length > 0)) {
        throw std::runtime_error("undefined direction");
    }
    return value * (1 / length);
}

template<size_t count>
double polynomial(const std::array<double, count>& coefficients, double time) {
    double value = coefficients.back();
    for (size_t i = count - 1; i > 0; --i) value = value * time + coefficients[i - 1];
    return value;
}

/*----------------------------------------------------------------------*/
// Ориентация эклиптики: IAU 2006, полная или сокращённая нутация.
orientation get_orientation(double jd_tt) {
    struct cache_entry { double jd_tt; orientation value; };
    static thread_local std::array<cache_entry, 64> cache{};
    static thread_local size_t next = 0;
    for (const auto& entry : cache)
        if (entry.jd_tt == jd_tt && jd_tt != 0) {
            return entry.value;
        }

    const double julian_centuries = (jd_tt - J2000) / 36525;
    orientation value{
        polynomial<6>({-.052928,10.556378,.4932044,-.00031238,-.000002788,.000000026},julian_centuries)*RADIANS_PER_ARCSEC,
        polynomial<6>({84381.412819,-46.811016,.0511268,.00053289,-.000000440,-.0000000176},julian_centuries)*RADIANS_PER_ARCSEC,
        polynomial<6>({-.041775,5038.481484,1.5584175,-.00018522,-.000026452,-.0000000148},julian_centuries)*RADIANS_PER_ARCSEC,
        polynomial<6>({84381.406,-46.836769,-.0001831,.00200340,-.000000576,-.0000000434},julian_centuries)*RADIANS_PER_ARCSEC,
        0, 0};
#ifdef JPL_USE_ERFA
    eraNut06a(J2000, jd_tt - J2000, &value.delta_psi, &value.delta_epsilon);
#else
    const std::array<double, 5> arguments = {
        normalize((485868.249036 + 1717915923.2178*julian_centuries)/3600)*RADIANS_PER_DEGREE,
        normalize((1287104.79305 + 129596581.0481*julian_centuries)/3600)*RADIANS_PER_DEGREE,
        normalize((335779.526232 + 1739527262.8478*julian_centuries)/3600)*RADIANS_PER_DEGREE,
        normalize((1072260.70369 + 1602961601.2090*julian_centuries)/3600)*RADIANS_PER_DEGREE,
        normalize((450160.398036 - 6962890.5431*julian_centuries)/3600)*RADIANS_PER_DEGREE};
    for (auto term = std::rbegin(NUTATION_TERMS); term != std::rend(NUTATION_TERMS); ++term) {
        const auto& row = *term;
        double phase = 0;
        for (size_t i = 0; i < arguments.size(); ++i) phase += row[i] * arguments[i];
        value.delta_psi += (row[5] + row[6]*julian_centuries)*std::sin(phase) + row[7]*std::cos(phase);
        value.delta_epsilon += (row[8] + row[9]*julian_centuries)*std::cos(phase) + row[10]*std::sin(phase);
    }
    value.delta_psi = (value.delta_psi / 1e7 - .000135) * RADIANS_PER_ARCSEC;
    value.delta_epsilon = (value.delta_epsilon / 1e7 + .000388) * RADIANS_PER_ARCSEC;
#endif
    cache[next++ % cache.size()] = {jd_tt, value};
    return value;
}

// Переводит ICRS в эклиптику даты с выбранной нутацией.
vector3 to_ecliptic(vector3 value, const orientation& axes, bool nutation) {
    return rotate_z(rotate_x(rotate_z(value, -axes.gamma), -axes.phi),
                    axes.psi + (nutation ? axes.delta_psi : 0));
}

// Вычисляет долготу, широту и склонение из одного направления.
coordinates to_angles(vector3 value, const orientation& axes, bool nutation) {
    if (!(norm(value) > 0)) {
        throw std::runtime_error("undefined direction");
    }
    const auto equatorial = rotate_x(value, axes.obliquity + (nutation ? axes.delta_epsilon : 0));
    return {normalize(std::atan2(value[1], value[0]) / RADIANS_PER_DEGREE),
        std::atan2(value[2], std::hypot(value[0], value[1])) / RADIANS_PER_DEGREE,
        std::atan2(equatorial[2], std::hypot(equatorial[0], equatorial[1])) / RADIANS_PER_DEGREE};
}

/*----------------------------------------------------------------------*/
// Масса внутри цилиндра / b², где b — прицельный параметр в радиусах Солнца.
double solar_mass_factor(double impact) {
    if (impact >= 1) {
        return 1 / (impact * impact);
    }
    impact = std::max(0.0, impact);
    const size_t index = std::min(size_t(impact * 256), size_t(255));
    const double offset = impact - double(index) / 256;
    const auto& row = SOLAR_COEFFICIENTS[index];
    return ((row[3] * offset + row[2]) * offset + row[1]) * offset + row[0];
}

// Отклоняет луч в поле Солнца с учётом конечного расстояния источника.
vector3 bend_light(vector3 direction, vector3 observer, vector3 emitter, vector3 sun) {
    const auto observer_radius = observer - sun, emitter_radius = emitter - sun;
    const double distance = norm(observer_radius), source_distance = norm(emitter_radius);
    if (distance <= SOLAR_RADIUS_KM || source_distance <= SOLAR_RADIUS_KM) {
        return direction;
    }
    const auto observer_unit = observer_radius * (1 / distance);
    const auto emitter_unit = emitter_radius * (1 / source_distance);
    const double denominator = .5 * dot(emitter_unit + observer_unit, emitter_unit + observer_unit);
    const double limb = SOLAR_RADIUS_KM * norm(emitter - observer) / (distance * source_distance);
    const double limb_denominator = .5 * limb * limb;
    if (!(limb_denominator > 0)) {
        return direction;
    }
    const double factor = denominator < limb_denominator
        ? solar_mass_factor(std::sqrt(denominator / limb_denominator)) / limb_denominator
        : 1 / denominator;
    return unit(direction + cross(direction, cross(observer_unit, emitter_unit)) * (SOLAR_GRAVITY_KM / distance * factor));
}

// Релятивистское преобразование направления в систему наблюдателя.
vector3 apply_aberration(vector3 direction, vector3 velocity) {
    const auto beta = velocity * (1 / SPEED_OF_LIGHT_KM_S);
    const double beta_squared = dot(beta, beta), projection = dot(direction, beta);
    if (beta_squared >= 1) {
        throw std::runtime_error("invalid observer velocity");
    }
    const double factor = std::sqrt(1 - beta_squared);
    return (direction * factor + beta * (1 + projection / (1 + factor))) * (1 / (1 + projection));
}

} // namespace

/*----------------------------------------------------------------------*/
// Приближённое преобразование TT в секунды TDB от J2000.
double tt_to_et(double jd_tt) {
    if (!std::isfinite(jd_tt)) {
        throw std::invalid_argument("invalid TT epoch");
    }
    const double julian_centuries = (jd_tt - J2000) / 36525;
    const double anomaly = (357.5277233 + 35999.05034*julian_centuries) * RADIANS_PER_DEGREE;
    return (jd_tt - J2000)*86400 + .001657*std::sin(anomaly) + .000022*std::sin(2*anomaly);
}

// Обозначение модели для воспроизводимости результатов.
const char* orientation_model() {
#ifdef JPL_USE_ERFA
    return "IAU2006/2000A-ERFA";
#else
    return "IAU2006/2000B";
#endif
}

// Создаёт независимый расчётный контекст.
astronomy::astronomy(const ephemeris& data, calculation_options options)
    : data_(data), options_(options) {
    if (!(options.slow_step_minutes >= MIN_STEP_MINUTES &&
          options.slow_step_minutes <= MAX_SLOW_STEP_MINUTES &&
          options.fast_step_minutes >= MIN_STEP_MINUTES &&
          options.fast_step_minutes <= MAX_FAST_STEP_MINUTES)) {
        throw std::invalid_argument("derivative step outside supported range");
    }
}

/*----------------------------------------------------------------------*/
// Геоцентрические видимые координаты физического тела.
coordinates astronomy::calculate_apparent_body(double jd_tt, int target) const {
    const double epoch = tt_to_et(jd_tt);
    const auto earth = data_.state(399, epoch);
    double emission = epoch;
    vector3 displacement{};
    for (int i = 0; i < 8; ++i) {
        displacement = data_.state(target, emission).position - earth.position;
        if (!options_.light_time) {
            break;
        }
        const double next = epoch - norm(displacement) / SPEED_OF_LIGHT_KM_S;
        if (std::abs(next - emission) < 1e-6) {
            break;
        }
        emission = next;
    }
    auto direction = unit(displacement);
    if (options_.solar_deflection && target != 10)
        direction = bend_light(direction, earth.position, earth.position + displacement, data_.state(10, epoch).position);
    if (options_.aberration) direction = apply_aberration(direction, earth.velocity);
    const auto axes = get_orientation(jd_tt);
    return to_angles(to_ecliptic(direction, axes, options_.nutation), axes, options_.nutation);
}

/*----------------------------------------------------------------------*/
// Истинные узлы и апогей мгновенной оскулирующей орбиты Луны.
coordinates astronomy::lunar_point(double jd_tt, int target) const {
    const auto moon = data_.relative(301, 399, tt_to_et(jd_tt));
    const auto axes = get_orientation(jd_tt);
    const auto radius_vector = to_ecliptic(moon.position, axes, false);
    const auto velocity = to_ecliptic(moon.velocity, axes, false);
    const auto momentum = cross(radius_vector, velocity);
    vector3 direction;
    if (target == TRUE_NODE || target == TRUE_SOUTH_NODE) {
        direction = {-momentum[1], momentum[0], 0};
        if (target == TRUE_SOUTH_NODE) direction = direction * -1;
    } else {
        direction = (cross(velocity, momentum) * (1 / LUNAR_GRAVITY_KM3_S2) - unit(radius_vector)) * -1;
    }
    return to_angles(rotate_z(direction, options_.nutation ? axes.delta_psi : 0), axes, options_.nutation);
}

// Средний узел и средний апогей из аргументов Делоне IERS 2010.
coordinates astronomy::mean_lunar(double jd_tt, int target) const {
    const double julian_centuries = (jd_tt - J2000) / 36525;
    const double node = polynomial<5>({450160.398036,-6962890.5431,7.4722,.007702,-.00005939},julian_centuries)/3600;
    const double latitude_arg = polynomial<5>({335779.526232,1739527262.8478,-12.7512,-.001037,.00000417},julian_centuries)/3600;
    const double anomaly = polynomial<5>({485868.249036,1717915923.2178,31.8792,.051635,-.00024470},julian_centuries)/3600;
    vector3 direction{1,0,0};
    if (target == MEAN_LILITH)
        direction = rotate_x(rotate_z(direction, normalize(latitude_arg-anomaly+180)*RADIANS_PER_DEGREE),5.1453964*RADIANS_PER_DEGREE);
    if (target == MEAN_SOUTH_NODE) direction = direction * -1;
    const auto axes = get_orientation(jd_tt);
    return to_angles(rotate_z(direction, normalize(node)*RADIANS_PER_DEGREE + (options_.nutation ? axes.delta_psi : 0)), axes, options_.nutation);
}

/*----------------------------------------------------------------------*/
// Радиальная скорость и уточнение момента реального апогея.
double astronomy::radial_rate(double jd_tt) const {
    const auto moon = data_.relative(301, 399, tt_to_et(jd_tt));
    return dot(moon.position, moon.velocity) / norm(moon.position);
}

// Уточняет корень радиальной скорости в апогее.
astronomy::apsis astronomy::apogee_root(double low, double high) const {
    if (!(radial_rate(low) >= 0 && radial_rate(high) <= 0)) {
        throw std::runtime_error("invalid apogee bracket");
    }
    for (int i = 0; i < 45 && high - low > 1e-8; ++i) {
        const double middle = (low + high) / 2;
        if (radial_rate(middle) > 0) low = middle;
        else high = middle;
    }
    const double jd_tt = (low + high) / 2;
    const auto axes = get_orientation(jd_tt);
    const auto position = to_angles(to_ecliptic(data_.relative(301,399,tt_to_et(jd_tt)).position,axes,false),axes,false);
    return {jd_tt, position.longitude, position.latitude};
}

// Интерполирует реальные апогеи полиномом пятой степени класса C².
coordinates astronomy::interpolate_lunar_apogee(double jd_tt) const {
    std::lock_guard<std::mutex> lock(apsis_mutex_);
    if (!(apsides_[1].jd_tt <= jd_tt && jd_tt <= apsides_[2].jd_tt && apsides_[2].jd_tt > apsides_[1].jd_tt)) {
        std::vector<apsis> roots;
        double low = std::floor(jd_tt) - (APOGEE_MARGIN_DAYS - 1);
        double rate = radial_rate(low);
        for (int i = 1; i <= 131; ++i) {
            const double high = low + 1, next_rate = radial_rate(high);
            if (rate > 0 && next_rate <= 0) roots.push_back(apogee_root(low, high));
            low = high;
            rate = next_rate;
        }
        auto next = std::upper_bound(roots.begin(), roots.end(), jd_tt,
                                     [](double time, const apsis& value) {
                                         return time < value.jd_tt;
                                     });
        if (next-roots.begin() < 2 || roots.end()-next < 2) {
            throw std::runtime_error("insufficient apogee coverage");
        }
        apsides_ = {next[-2],next[-1],next[0],next[1]};
    }
    const auto& apogees = apsides_;
    const double width = apogees[2].jd_tt-apogees[1].jd_tt, fraction = (jd_tt-apogees[1].jd_tt)/width;
    const auto interpolate = [&](const std::array<double,4>& values) {
        const auto node_derivatives = [&](int index) {
            const double left = apogees[index].jd_tt - apogees[index - 1].jd_tt;
            const double right = apogees[index + 1].jd_tt - apogees[index].jd_tt;
            const double left_slope = (values[index] - values[index - 1]) / left;
            const double right_slope = (values[index + 1] - values[index]) / right;
            return std::array<double,2>{(right*left_slope+left*right_slope)/(left+right),2*(right_slope-left_slope)/(left+right)};
        };
        const auto start = node_derivatives(1), stop = node_derivatives(2);
        const double c0 = values[1];
        const double c1 = width * start[0];
        const double c2 = .5 * width * width * start[1];
        const double gap = values[2]-c0-c1-c2;
        const double slope = width * stop[0] - c1 - 2 * c2;
        const double curvature = width * width * stop[1] - 2 * c2;
        // Коэффициенты пятой степени из условий в двух соседних апогеях.
        return polynomial<6>({c0, c1, c2,
                              10 * gap - 4 * slope + .5 * curvature,
                              -15 * gap + 7 * slope - curvature,
                              6 * gap - 3 * slope + .5 * curvature}, fraction);
    };
    std::array<double,4> longitude{}, latitude{};
    longitude[0] = apogees[0].longitude;
    latitude[0] = apogees[0].latitude;
    for (size_t i = 1; i < apogees.size(); ++i) {
        longitude[i] = longitude[i-1] + angle_difference(apogees[i].longitude,apogees[i-1].longitude);
        latitude[i] = apogees[i].latitude;
    }
    const auto axes = get_orientation(jd_tt);
    const double lon = interpolate(longitude)*RADIANS_PER_DEGREE + (options_.nutation ? axes.delta_psi : 0);
    const double lat = interpolate(latitude)*RADIANS_PER_DEGREE;
    return to_angles({std::cos(lat)*std::cos(lon),std::cos(lat)*std::sin(lon),std::sin(lat)},axes,options_.nutation);
}

/*----------------------------------------------------------------------*/
// Выбирает математическую модель точки по идентификатору.
coordinates astronomy::point(double jd_tt, int target) const {
    if (!(jd_tt >= MODEL_START_JD_TT && jd_tt < MODEL_STOP_JD_TT)) {
        throw std::invalid_argument("TT epoch outside supported model interval (1500-2700)");
    }
    if (target == MEAN_NODE || target == MEAN_SOUTH_NODE || target == MEAN_LILITH) {
        return mean_lunar(jd_tt,target);
    }
    if (target == TRUE_NODE || target == TRUE_SOUTH_NODE || target == TRUE_LILITH) {
        return lunar_point(jd_tt,target);
    }
    if (target == INTERPOLATED_LILITH) {
        return interpolate_lunar_apogee(jd_tt);
    }
    if (target <= 0 || target == 399) {
        throw std::invalid_argument("invalid geocentric target");
    }
    return calculate_apparent_body(jd_tt,target);
}

// Скорость по разностной схеме четвёртого порядка с фактическим шагом JD.
coordinates astronomy::calculate(double jd_tt, int target) const {
    auto result = point(jd_tt,target);
    const bool rapid = target == 301 || target == TRUE_NODE || target == TRUE_SOUTH_NODE || target == TRUE_LILITH;
    const double step = (rapid ? options_.fast_step_minutes : options_.slow_step_minutes) / 1440;
    const double outer_left = jd_tt - step;
    const double outer_right = jd_tt + step;
    const double inner_left = jd_tt - step / 2;
    const double inner_right = jd_tt + step / 2;

    if (!(outer_left < inner_left && inner_left < inner_right && inner_right < outer_right)) {
        throw std::invalid_argument("derivative step below JD resolution");
    }

    /*----------------------------------------------------------------------*/
    // Две центральные разности с фактическими интервалами JD.
    const double outer = angle_difference(point(outer_right, target).longitude,
                                          point(outer_left, target).longitude) /
                         (outer_right - outer_left);
    const double inner = angle_difference(point(inner_right, target).longitude,
                                          point(inner_left, target).longitude) /
                         (inner_right - inner_left);
    const double ratio = ((outer_right - outer_left) / (inner_right - inner_left)) *
                         ((outer_right - outer_left) / (inner_right - inner_left));

    /*----------------------------------------------------------------------*/
    // Экстраполяция Ричардсона и направление движения.
    result.speed = (ratio * inner - outer) / (ratio - 1);
    result.retrograde = result.speed < 0;
    return result;
}

/*----------------------------------------------------------------------*/
// Проверяет покрытие с запасом для скоростей, света и лунных апогеев.
void astronomy::require_coverage(double start, double stop, int target) const {
    if (!std::isfinite(start) || !std::isfinite(stop) || start > stop) {
        throw std::invalid_argument("invalid TT interval");
    }
    const double derivative_margin = std::max(options_.fast_step_minutes, options_.slow_step_minutes) / 1440;
    if (start - derivative_margin < MODEL_START_JD_TT ||
        stop + derivative_margin >= MODEL_STOP_JD_TT) {
        throw std::invalid_argument("TT interval outside supported model interval (1500-2700)");
    }
    if (target == MEAN_NODE || target == MEAN_SOUTH_NODE || target == MEAN_LILITH) {
        return;
    }
    if (target <= 0 && target != TRUE_NODE && target != TRUE_SOUTH_NODE &&
        target != TRUE_LILITH && target != INTERPOLATED_LILITH)
        throw std::invalid_argument("invalid target");
    if (target == 399) {
        throw std::invalid_argument("invalid geocentric target");
    }
    const double margin = std::max(options_.fast_step_minutes, options_.slow_step_minutes) / 1440;
    const double first = start - margin, last = stop + margin;
    const bool lunar = target == TRUE_NODE || target == TRUE_SOUTH_NODE ||
                       target == TRUE_LILITH || target == INTERPOLATED_LILITH;
    if (lunar) {
        const double lower = target == INTERPOLATED_LILITH ? std::floor(first) - 65 : first;
        const double upper = target == INTERPOLATED_LILITH ? std::floor(last) + 66 : last;
        data_.require_coverage(301, tt_to_et(lower), tt_to_et(upper));
        data_.require_coverage(399, tt_to_et(lower), tt_to_et(upper));
        return;
    }
    // Суточный запас консервативен для проверенных объектов Солнечной системы.
    const double lower = tt_to_et(first), upper = tt_to_et(last);
    data_.require_coverage(399, lower, upper);
    if (options_.solar_deflection && target != 10) data_.require_coverage(10, lower, upper);
    data_.require_coverage(target, lower - (options_.light_time ? 86400 : 0), upper);
}

} // namespace jpl
