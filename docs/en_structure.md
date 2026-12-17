# Project structure

## Root

- `CMakeLists.txt` — C++ static, C ABI, CPython and test targets.
- `README.md`, `CHANGELOG.md`, `CONTRIBUTING.md`, `SECURITY.md`, `THIRD_PARTY_NOTICES.md`, `LICENSE`, `NOTICE.txt` — main documentation and licenses.
- `SOURCE_SHA256SUMS.txt` — checksums of sources, tests and examples.
- `SHA256SUMS.txt` — checksums of the distribution files.
- `build_matrix.json` — list of prebuilt binaries, platforms and hashes.
- `.github/workflows/build.yml` — CI build and smoke tests.
- `.clang-format`, `.editorconfig`, `.gitignore` — formatting and repository settings.

## Directories

- `include/` — public headers `jpl_c.h`, `astronomy.hpp`, `spk_reader.hpp`.
- `src/` — core implementation, C ABI and `nutation_terms.inc`, `solar_mass.inc`.
- `bindings/php/` — standalone PHP 8 implementation; `bindings/python/` — CPython binding and module.
- `bin/` — prebuilt binaries:
  - `bin/windows/{x86,x64}/cp{311,312,313,314}/` — `.pyd`, `jpl_ephemeris.py`, DLL, import LIB and `jpl_c.h`;
  - `bin/linux-x86_64/` — C ABI `.so` and CPython 3.13;
  - `bin/linux-x86_64-erfa/` — full ERFA profile;
  - `bin/linux-i386/`, `bin/linux-arm64/` — cross-builds;
  - `bin/android/{arm64-v8a,armeabi-v7a,x86,x86_64}/` — `.so`, `jpl_c.h` and `native_acceptance`.
- `examples/` — runnable examples for Python, PHP, C and C++.
- `tests/` — CTest, smoke, input contract, NumPy/SWE/PHP comparisons, portable vectors and Android check.
- `tools/` — ephemeris downloader, catalog and table synchronization.
- `licenses/` — third-party notices (ERFA, NDK).

## Documentation (`docs/`)

- `ru_overview.md`, `en_overview.md` — overview, data sources and choosing a package.
- `ru_algorithms.md`, `en_algorithms.md` — mathematics, DAF/SPK and implementation details.
- `ru_api.md`, `en_api.md` — C++, C ABI, CPython and PHP API.
- `ru_engineering_monograph.html` — engineering monograph (HTML, Russian).
- `ru_batch_api.md`, `en_batch_api.md` — batch requests and body names.
- `ru_settings.md`, `en_settings.md` — options and comparison with SWE.
- `ru_examples.md`, `en_examples.md` — complete response examples.
- `ru_maximum_deviations.md`, `en_maximum_deviations.md` — deviations from references.
- `ru_tests.md`, `en_tests.md` — validation method and reproducibility.
- `ru_build.md`, `en_build.md` — building and deployment.
- `ru_release.md`, `en_release.md` — licensing and limitations.
- `ru_history.md`, `en_history.md` — version history.
- `ru_structure.md`, `en_structure.md` — this structure.
- `supported_nodes.json` — machine-readable body names.

## Results (`results/`)

- `results/current/` — saved numerical comparisons and RC summaries (SWE, PHP, BSP reader, stations, solar occultations).
- `results/examples/` — reference example outputs.
- `results/linux/erfa/` — results and helper script for the full ERFA check.
- `results/linux/build_cross.sh` — Linux i686/ARM64 cross-build script.
