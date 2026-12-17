#include "astronomy.hpp"
#include <iostream>

/*----------------------------------------------------------------------*/
// Вычисляет выбранные точки и полный каталог двумя вызовами C++ API.
int main(int argc, char** argv) {
    if (argc != 3) {
        return 1;
    }
    try {
        jpl::ephemeris data;
        data.load(argv[1]);
        const double jd_tt = 2448778.920812315;
        const jpl::astronomy selected_engine(data);
        const auto objects = selected_engine.calculate_selected(jd_tt, {"venus", "moon", "true_node"});
        std::cout << jpl::coordinates_to_json(objects) << '\n';

        data.load(argv[2]);
        const jpl::astronomy full_engine(data);
        std::cout << full_engine.calculate_all_json(jd_tt) << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 2;
    }
    return 0;
}
