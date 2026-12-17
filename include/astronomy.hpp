#pragma once
#include "spk_reader.hpp"
#include <string>
#include <vector>

namespace jpl {

// Допустимое окно современной модели; не гарантия точности на всём интервале.
constexpr double MODEL_START_JD_TT = 2268923.5; // 1500-01-01
constexpr double MODEL_STOP_JD_TT = 2707579.5;  // 2701-01-01, исключая границу
constexpr double MIN_STEP_MINUTES = 1;
constexpr double MAX_SLOW_STEP_MINUTES = 160;
constexpr double MAX_FAST_STEP_MINUTES = 20;

struct calculation_options {
    bool light_time = true;
    bool solar_deflection = true;
    bool aberration = true;
    bool nutation = true;
    double slow_step_minutes = 20;
    double fast_step_minutes = 5;
};

struct coordinates {
    double longitude = 0;
    double latitude = 0;
    double declination = 0;
    double speed = 0;
    bool retrograde = false;
};

// Отрицательные коды обозначают условные лунные точки, остальные — NAIF ID.
constexpr int MEAN_NODE = -1;
constexpr int TRUE_NODE = -2;
constexpr int MEAN_LILITH = -3;
constexpr int TRUE_LILITH = -4;
constexpr int INTERPOLATED_LILITH = -5;
constexpr int MEAN_SOUTH_NODE = -6;
constexpr int TRUE_SOUTH_NODE = -7;

// Совместимость с именами первого RC.
constexpr int mean_node = MEAN_NODE, true_node = TRUE_NODE, mean_lilith = MEAN_LILITH;
constexpr int true_lilith = TRUE_LILITH, interpolated_lilith = INTERPOLATED_LILITH;
constexpr int mean_south_node = MEAN_SOUTH_NODE, true_south_node = TRUE_SOUTH_NODE;

// Имя принадлежит неизменяемому каталогу стандартных объектов.
struct named_coordinates {
    const char* name;
    coordinates value;
};
using coordinate_batch = std::vector<named_coordinates>;
constexpr size_t STANDARD_BODY_COUNT = 18;

// Сериализует готовый набор без повторного расчёта.
std::string coordinates_to_json(const coordinate_batch& objects);

class astronomy {
    // Снимок каталога: последующая загрузка в исходный объект не меняет расчёт.
    const ephemeris data_;
    calculation_options options_;
    struct apsis { double jd_tt, longitude, latitude; };
    mutable std::mutex apsis_mutex_;
    mutable std::array<apsis, 4> apsides_{};

    coordinates calculate_apparent_body(double jd_tt, int target) const;
    coordinates lunar_point(double jd_tt, int target) const;
    coordinates mean_lunar(double jd_tt, int target) const;
    coordinates interpolate_lunar_apogee(double jd_tt) const;
    double radial_rate(double jd_tt) const;
    apsis apogee_root(double low, double high) const;
public:
    explicit astronomy(const ephemeris& data, calculation_options options = {});
    coordinates point(double jd_tt, int target) const;
    coordinates calculate(double jd_tt, int target) const;
    void require_coverage(double start_jd_tt, double stop_jd_tt, int target) const;
    coordinate_batch calculate_selected(double jd_tt, const std::vector<std::string>& names) const;
    coordinate_batch calculate_all(double jd_tt) const;
    std::string calculate_selected_json(double jd_tt, const std::vector<std::string>& names) const;
    std::string calculate_all_json(double jd_tt) const;
};

double tt_to_et(double jd_tt);
const char* orientation_model();

} // namespace jpl
