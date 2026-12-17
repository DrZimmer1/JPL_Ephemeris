"""Интерфейс к нативной библиотеке; дата расчёта — JD TT."""
import math
import os
import sys
import _jpl_ephemeris as native

BODY_IDS = {
    "sun": 10, "moon": 301, "mercury": 199, "venus": 299,
    "mars": 4, "jupiter": 5, "saturn": 6, "uranus": 7,
    "neptune": 8, "pluto": 9, "chiron": 20002060,
    "mean_node": -1, "true_node": -2, "mean_lilith": -3,
    "true_lilith": -4, "interpolated_lilith": -5,
    "mean_south_node": -6, "true_south_node": -7,
}


# ----------------------------------------------------------------------
# Контекст владеет файлами, настройки других контекстов не затрагиваются.
class ephemeris:
    # Проверяет параметры перед созданием нативного контекста.
    def __init__(self, paths=(), *, light_time=True, solar_deflection=True,
                 aberration=True, nutation=True, slow_step_minutes=20,
                 fast_step_minutes=5, memory_limit=128 * 1024 * 1024):
        if type(memory_limit) is not int:
            raise TypeError("memory_limit must be an integer")
        if not 0 <= memory_limit <= 2 * sys.maxsize + 1:
            raise ValueError("memory_limit outside platform range")
        for flag in (light_time, solar_deflection, aberration, nutation):
            if type(flag) is not bool:
                raise TypeError("calculation flags must be bool")
        for step, maximum in ((slow_step_minutes, 160), (fast_step_minutes, 20)):
            if type(step) not in (int, float) or not 1 <= step <= maximum:
                raise ValueError("derivative step outside supported range")
        self._context = native.create_context(
            light_time, solar_deflection, aberration, nutation,
            slow_step_minutes, fast_step_minutes,
        )
        self.memory_limit = memory_limit
        for path in paths:
            self.load(path)

    # Подключает очередной файл; последний имеет приоритет.
    def load(self, path):
        native.load_kernel(self._context, os.fspath(path), self.memory_limit)

    # Возвращает координаты ICRS и скорость в км/с.
    def state(self, target, epoch):
        return native.state(self._context, target, epoch)

    # Проверяет покрытие в секундах TDB.
    def require_coverage(self, target, start, stop):
        native.require_coverage(self._context, target, start, stop)

    # Проверяет весь интервал JD TT до дорогостоящего поиска.
    def require_calculation_coverage(self, target, start, stop):
        if isinstance(target, str):
            target = BODY_IDS[target.lower()]
        native.require_calculation_coverage(self._context, target, start, stop)

    # Возвращает углы, скорость и булев признак ретроградности.
    def calculate(self, target, jd_tt):
        if isinstance(target, str):
            target = BODY_IDS[target.lower()]
        return native.calculate(self._context, target, jd_tt)

    # ----------------------------------------------------------------------
    # Возвращает только запрошенные точки одним нативным вызовом.
    def calculate_selected(self, names, jd_tt):
        return native.calculate_selected(self._context, names, jd_tt)

    # Возвращает выборочный JSON, сформированный в нативном ядре.
    def calculate_selected_json(self, names, jd_tt):
        return native.calculate_selected_json(self._context, names, jd_tt)

    # Возвращает все 18 стандартных точек одним нативным вызовом.
    def calculate_all(self, jd_tt):
        return native.calculate_all(self._context, jd_tt)

    # Возвращает полный JSON, сформированный в нативном ядре.
    def calculate_all_json(self, jd_tt):
        return native.calculate_all_json(self._context, jd_tt)

    # Указывает реально используемую модель ориентации.
    @staticmethod
    def orientation_model():
        return native.orientation_model()
