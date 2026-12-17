# Сборка и развёртывание

## Linux

Требования: CMake 3.18+, компилятор C++17, заголовки CPython выбранной версии. Для C ABI без Python используйте `-DJPL_BUILD_PYTHON=OFF`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build --prefix release
PYTHONPATH=release/python python tests/smoke.py --library release/lib/libjpl_ephemeris.so
```

Готовые файлы в `bin/linux-x86_64/`: `libjpl_ephemeris.so`, `_jpl_ephemeris.cpython-313-x86_64-linux-gnu.so`, `jpl_ephemeris.py`. Проверено на Linux x86-64, GCC 14.2, CPython 3.13.5. Это не универсальный manylinux wheel; для другой версии Python или более старой glibc соберите на целевой платформе. `ldd` показывает системные зависимости. Для C++ можно использовать статический `jpl_core` и заголовки из `release/include`.

## Windows (.pyd и DLL)

Установите Visual Studio 2022 Build Tools с C++ desktop workload, CMake и 64-битный CPython нужной версии. В терминале разработчика:

```powershell
cmake -S . -B build -A x64 -DPython3_EXECUTABLE="C:/Python313/python.exe"
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix release
$env:PYTHONPATH = "$PWD/release/python"
python tests/smoke.py --library release/bin/jpl_ephemeris.dll
```

Имя `.pyd` выбирается CMake/CPython по ABI. Не переименовывайте Linux `.so` в `.pyd`. Для Python 3.11, 3.12, 3.13 и 3.14 нужны отдельные сборки. Workflow `.github/workflows/build.yml` содержит матрицу Linux/Windows, smoke-тест и выгрузку артефактов. В поставке есть готовые `.pyd` в `bin/windows/{x86,x64}/cp{311,312,313,314}/`.

## Сборка Windows для всех ABI

Для x86 нужен 32-битный CPython и `-G "Visual Studio 17 2022" -A Win32`, для x64 — 64-битный CPython и `-A x64`. Для каждой из восьми ABI (CPython 3.11–3.14, обычный GIL Release) используется отдельный каталог сборки. После сборки выполняются `ctest -C Release`, `tests/input_contract.py`, `tests/smoke.py --library ...`, `tests/acceptance/check_native.py` и `tests/acceptance/check_batch.py`. Нужны точный `EXT_SUFFIX`, PE machine, `dumpbin /exports /dependents`, MSVC/UCRT и корректная обработка путей с кириллицей. Win32 не поддерживает файлы больше `SIZE_MAX`. Готовая Linux `.so` имеет SONAME `libjpl_ephemeris.so.1`; для C-потребителя поставлены идентичные файлы `.so` и `.so.1` (ZIP без symlink).

## Использование готовых Windows-бинарников

Выберите каталог по разрядности *интерпретатора*, а не Windows, и его версии. Например, для Python 3.13 x64:

```powershell
$env:PYTHONPATH = "$PWD/bin/windows/x64/cp313"
python -c "import struct, sys, _jpl_ephemeris; print(sys.version, struct.calcsize('P')*8, _jpl_ephemeris.__file__)"
python tests/acceptance/check_native.py --data ephemerides --library bin/windows/x64/cp313/jpl_ephemeris.dll --bits 64 --out windows_acceptance.json
```

Нужен обычный GIL Release CPython и VC++ Redistributable 2015–2022 соответствующей разрядности. Для C используйте DLL, `.lib` и `jpl_c.h` из выбранного каталога; Python ему не нужен. Для Python достаточно `.pyd` и `jpl_ephemeris.py`. Состав готовых файлов и их хеши — в `build_matrix.json`.

## Полная нутация ERFA

Установите ERFA с заголовками и библиотекой для целевой системы. Повторите сборку с `-DJPL_USE_ERFA=ON` в отдельном каталоге. Проверьте `orientation_model()` и наличие динамической зависимости, если ERFA собрана динамически. Полный профиль собирается и проверяется на Linux x86-64; стандартный профиль — встроенный IAU 2000B. PHP использует только встроенный профиль.

## PHP на хостинге

Скопируйте три файла `bindings/php/` и BSP на сервер, лучше за пределы document root. Требуется 64-битный PHP 8.0+; проверено на 8.4.24. Никакие `exec`, FFI, Composer и расширение C++ не нужны. Нужны разрешения `fopen`, `fseek`, `fread`, `unpack`. Проверьте лимиты времени запроса, памяти и максимального размера загрузки. Длительные поиски разбивайте на задачи, а не держите один HTTP-запрос. Нагрузочные характеристики зависят от конкретного хостинга.

## Android

Готовые `.so` лежат в `bin/android/`. Сборка использует CMake-проект `tests/acceptance/android`, NDK r27, API 24 и статическую libc++:

```sh
cmake -S tests/acceptance/android -B build/android-arm64-v8a -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DANDROID_STL=c++_static -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/android-arm64-v8a --parallel 2
```

Для остальных ABI замените `arm64-v8a` на `armeabi-v7a`, `x86` или `x86_64`. JNI-обвязка не включена. Linux и Android ELF не взаимозаменяемы; BSP внутри APK требуют обычного файлового доступа.

## Кросс-сборка Linux i686 и ARM64

Скрипт `results/linux/build_cross.sh` собирает C ABI для i686 и ARM64 с установленными кросс-компиляторами GCC 14, распакованными заголовками CPython и целевыми sysroot:

```sh
sh results/linux/build_cross.sh . /path/to/target_headers /path/to/output
```

Готовые сборки находятся в `bin/linux-i386/` и `bin/linux-arm64/`. Для ERFA на x86-64 используйте отдельную сборку с `-DJPL_USE_ERFA=ON`; пример проверки применения углов — `results/linux/erfa/check_orientation.py`.
