# Building and deployment

## Linux

Requirements: CMake 3.18+, C++17 compiler, headers for the selected CPython. For C ABI without Python use `-DJPL_BUILD_PYTHON=OFF`.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cmake --install build --prefix release
PYTHONPATH=release/python python tests/smoke.py --library release/lib/libjpl_ephemeris.so
```

Prebuilt files in `bin/linux-x86_64/`: `libjpl_ephemeris.so`, `_jpl_ephemeris.cpython-313-x86_64-linux-gnu.so`, `jpl_ephemeris.py`. Built and tested on Linux x86-64, GCC 14.2, CPython 3.13.5. This is not a universal manylinux wheel; rebuild for other Python versions or older glibc. `ldd` lists system dependencies. C++ consumers may link static `jpl_core` and use `release/include` headers.

## Windows (.pyd and DLL)

Install Visual Studio 2022 Build Tools with the C++ desktop workload, CMake and the required 64-bit CPython. In a developer terminal:

```powershell
cmake -S . -B build -A x64 -DPython3_EXECUTABLE="C:/Python313/python.exe"
cmake --build build --config Release --parallel
cmake --install build --config Release --prefix release
$env:PYTHONPATH = "$PWD/release/python"
python tests/smoke.py --library release/bin/jpl_ephemeris.dll
```

CMake/CPython selects the ABI-specific `.pyd` name. Do not rename a Linux `.so` into a `.pyd`. Python 3.11, 3.12, 3.13 and 3.14 require separate builds. `.github/workflows/build.yml` provides a Linux/Windows matrix, smoke tests and artifacts. Prebuilt `.pyd` files are supplied in `bin/windows/{x86,x64}/cp{311,312,313,314}/`.

## Windows builds for all ABIs

Use 32-bit CPython with `-G "Visual Studio 17 2022" -A Win32`, and 64-bit CPython with `-A x64`. Use a separate build directory for each of the eight normal GIL Release CPython 3.11–3.14 ABIs. After building, run `ctest -C Release`, `tests/input_contract.py`, `tests/smoke.py --library ...`, `tests/acceptance/check_native.py` and `tests/acceptance/check_batch.py`. Check the exact `EXT_SUFFIX`, PE machine, `dumpbin /exports /dependents`, MSVC/UCRT runtime and paths containing Cyrillic. Win32 rejects files exceeding `SIZE_MAX`. The Linux `.so` has SONAME `libjpl_ephemeris.so.1`; the ZIP provides identical `.so` and `.so.1` files instead of symlinks.

## Using the Windows binaries

Select the directory by the interpreter's bitness and version, not the OS bitness. For CPython 3.13 x64:

```powershell
$env:PYTHONPATH = "$PWD/bin/windows/x64/cp313"
python -c "import struct, sys, _jpl_ephemeris; print(sys.version, struct.calcsize('P')*8, _jpl_ephemeris.__file__)"
python tests/acceptance/check_native.py --data ephemerides --library bin/windows/x64/cp313/jpl_ephemeris.dll --bits 64 --out windows_acceptance.json
```

Use normal GIL Release CPython and the matching VC++ Redistributable 2015–2022. C consumers use the DLL, `.lib` and `jpl_c.h` from a matching directory; Python is not needed. Python consumers use the `.pyd` and wrapper. The list of prebuilt files and hashes is in `build_matrix.json`.

## Full ERFA nutation

Install ERFA headers and libraries for the target platform. Rebuild with `-DJPL_USE_ERFA=ON` in a separate build directory. Verify `orientation_model()` and the runtime dependency if ERFA is dynamic. The optional profile is built and tested on Linux x86-64; the standard profile embeds IAU 2000B. PHP implements only the built-in profile.

## PHP hosting

Upload the three files in `bindings/php/` and BSPs, preferably outside the document root. Requires 64-bit PHP 8.0+; tested on 8.4.24. No `exec`, FFI, Composer or C++ extension is needed. The host must permit `fopen`, `fseek`, `fread`, `unpack`. Check request time, memory and upload limits. Split long searches into jobs instead of a single HTTP request. Load behaviour depends on the hosting provider.

## Android

Prebuilt `.so` files are in `bin/android/`. The build uses `tests/acceptance/android`, NDK r27, API 24 and static libc++:

```sh
cmake -S tests/acceptance/android -B build/android-arm64-v8a -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-24 \
  -DANDROID_STL=c++_static -DANDROID_SUPPORT_FLEXIBLE_PAGE_SIZES=ON \
  -DCMAKE_BUILD_TYPE=Release
cmake --build build/android-arm64-v8a --parallel 2
```

Replace `arm64-v8a` with `armeabi-v7a`, `x86` or `x86_64` for the other ABIs. No JNI binding is supplied. Linux and Android ELF are not interchangeable; BSPs inside APKs need ordinary file access.

## Linux i686 and ARM64 cross-builds

`results/linux/build_cross.sh` builds the C ABI for i686 and ARM64 with cross GCC 14, extracted CPython headers and target sysroots:

```sh
sh results/linux/build_cross.sh . /path/to/target_headers /path/to/output
```

Prebuilt libraries are in `bin/linux-i386/` and `bin/linux-arm64/`. For ERFA on x86-64 use a separate build with `-DJPL_USE_ERFA=ON`; see `results/linux/erfa/check_orientation.py` for an orientation check.
