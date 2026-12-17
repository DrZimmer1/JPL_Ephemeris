#include "astronomy.hpp"
#include <iomanip>
#include <iostream>

namespace {
/*----------------------------------------------------------------------*/
// Штатные объекты и математические точки.
constexpr struct body_info {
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
}

/*----------------------------------------------------------------------*/
// Создаёт неизменяемый снимок данных и выводит все поля в TSV.
int main(int argc, char** argv)
{
    constexpr double JD_TT = 2451545.0;
    if (argc != 3) {
        std::cerr << "Usage: full_cpp PLANETS_BSP CHIRON_BSP\n";
        return 2;
    }
    try {
        jpl::ephemeris data;
        data.load(argv[1]);
        data.load(argv[2]);
        jpl::astronomy engine(data);

        /*----------------------------------------------------------------------*/
        // Каждый вызов возвращает координаты только одного объекта.
        std::cout << std::setprecision(17)
                  << "body\tlongitude\tlatitude\tdeclination\tspeed\tretrograde\n";
        for (const auto& body : BODIES) {
            engine.require_coverage(JD_TT, JD_TT, body.target);
            const auto result = engine.calculate(JD_TT, body.target);
            std::cout << body.name << '\t' << result.longitude << '\t'
                      << result.latitude << '\t' << result.declination << '\t'
                      << result.speed << '\t' << result.retrograde << '\n';
        }
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
