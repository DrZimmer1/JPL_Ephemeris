# Структура проекта

## Корень

- `CMakeLists.txt` — цели C++ static, C ABI, CPython и тесты.
- `README.md`, `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `THIRD_PARTY_NOTICES.md`, `LICENSE`, `NOTICE.txt` — основная документация и лицензии.
- `SOURCE_SHA256SUMS.txt` — хеши исходников, тестов и примеров.
- `SHA256SUMS.txt` — контрольные суммы файлов поставки.
- `build_matrix.json` — перечень готовых бинарников, их платформ и хешей.
- `.github/workflows/build.yml` — CI-сборка и smoke-тесты.
- `.clang-format`, `.editorconfig`, `.gitignore` — настройки форматирования и репозитория.

## Каталоги

- `include/` — публичные заголовки `jpl_c.h`, `astronomy.hpp`, `spk_reader.hpp`.
- `src/` — реализация ядра, C ABI и таблицы `nutation_terms.inc`, `solar_mass.inc`.
- `bindings/php/` — автономная PHP 8-реализация; `bindings/python/` — CPython-обёртка и модуль.
- `bin/` — готовые сборки:
  - `bin/windows/{x86,x64}/cp{311,312,313,314}/` — `.pyd`, `jpl_ephemeris.py`, DLL, import LIB и `jpl_c.h`;
  - `bin/linux-x86_64/` — C ABI `.so` и CPython 3.13;
  - `bin/linux-x86_64-erfa/` — профиль с полной ERFA;
  - `bin/linux-i386/`, `bin/linux-arm64/` — кросс-сборки;
  - `bin/android/{arm64-v8a,armeabi-v7a,x86,x86_64}/` — `.so`, `jpl_c.h` и `native_acceptance`.
- `examples/` — исполняемые примеры для Python, PHP, C и C++.
- `tests/` — CTest, smoke, входной контракт, сравнения с NumPy/SWE/PHP, переносимые векторы и Android-проверка.
- `tools/` — загрузчик эфемерид, каталог и синхронизация таблиц.
- `licenses/` — уведомления третьих сторон (ERFA, NDK).

## Документация (`docs/`)

- `ru_overview.md`, `en_overview.md` — обзор, источники данных и выбор пакета.
- `ru_algorithms.md`, `en_algorithms.md` — математика, DAF/SPK и вычислительные детали.
- `ru_api.md`, `en_api.md` — C++, C ABI, CPython и PHP API.
- `ru_engineering_monograph.html` — инженерная монография (HTML, русский).
- `ru_batch_api.md`, `en_batch_api.md` — пакетные запросы и имена объектов.
- `ru_settings.md`, `en_settings.md` — параметры и сравнение с SWE.
- `ru_examples.md`, `en_examples.md` — примеры полного ответа.
- `ru_maximum_deviations.md`, `en_maximum_deviations.md` — отклонения относительно референсов.
- `ru_tests.md`, `en_tests.md` — методика испытаний и воспроизведение.
- `ru_build.md`, `en_build.md` — сборка и развёртывание.
- `ru_release.md`, `en_release.md` — лицензии и ограничения.
- `ru_history.md`, `en_history.md` — история версий.
- `ru_structure.md`, `en_structure.md` — эта структура.
- `supported_nodes.json` — машиночитаемый список имён.

## Результаты (`results/`)

- `results/current/` — сохранённые численные сравнения и сводки RC (SWE, PHP, чтение BSP, стационарность, солнечные покрытия).
- `results/examples/` — эталонные выводы примеров.
- `results/linux/erfa/` — результаты и вспомогательный скрипт проверки полной ERFA.
- `results/linux/build_cross.sh` — сценарий кросс-сборки Linux i686/ARM64.
