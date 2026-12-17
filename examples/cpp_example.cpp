#include "astronomy.hpp"
#include <iostream>

// Пример отдельного расчёта; путь к BSP передаётся в аргументе.
int main(int argc, char** argv) {
    if (argc != 2) {
        return 2;
    }
    jpl::ephemeris data;
    data.load(argv[1]);
    jpl::astronomy engine(data);
    engine.require_coverage(2451545.0, 2451545.0, 299);
    const auto result = engine.calculate(2451545.0, 299);
    std::cout << result.longitude << '\n';
    return 0;
}
