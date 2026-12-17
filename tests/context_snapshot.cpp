#include "astronomy.hpp"
#include <iostream>

/*----------------------------------------------------------------------*/
// Проверяет, что подключение нового файла не изменяет старый C++ контекст.
int main(int argc, char** argv) {
    if (argc != 3) {
        return 2;
    }
    jpl::ephemeris data;
    data.load(argv[1]);
    jpl::astronomy original(data);
    const auto before = original.calculate(2451545.0, jpl::INTERPOLATED_LILITH);
    data.load(argv[2]);
    const auto after = original.calculate(2451545.0, jpl::INTERPOLATED_LILITH);
    const auto unchanged = before.longitude == after.longitude && before.speed == after.speed;
    jpl::astronomy updated(data);
    const auto new_result = updated.calculate(2451545.0, jpl::INTERPOLATED_LILITH);
    if (!unchanged || new_result.longitude == before.longitude) {
        return 1;
    }
    std::cout << "C++ context snapshot PASS\n";
    return 0;
}
