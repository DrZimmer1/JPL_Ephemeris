# JPL Ephemeris

Independent, offline C++17 astronomical engine for NASA/JPL DAF/SPK kernels,
with native CPython bindings, a C ABI and a standalone PHP 8 implementation.

**Version 0.1.2 RC3**
Native single, selected and full requests are supported in C++, C ABI, CPython and PHP.
Prebuilt binaries are provided for Linux, Windows and Android; source builds are
also available for additional targets. Raw historical kernel support is distinct
from validated apparent-coordinate accuracy.

| Documentation | Русский | English |
|---|---|---|
| Quick start, capabilities, ephemeris packages | [Обзор](docs/ru_overview.md) | [Overview](docs/en_overview.md) |
| Algorithms and binary formats | [Математика](docs/ru_algorithms.md) | [Algorithms](docs/en_algorithms.md) |
| Configuration and comparison with SWE | [Настройки](docs/ru_settings.md) | [Settings](docs/en_settings.md) |
| Batch API and selected body names | [Пакетный API](docs/ru_batch_api.md) | [Batch API](docs/en_batch_api.md) |
| C++, Python, PHP and C ABI | [API](docs/ru_api.md) | [API](docs/en_api.md) |
| Engineering monograph (HTML) | [Монография](docs/ru_engineering_monograph.html) | Russian only |
| Complete response examples (18 objects) | [Примеры](docs/ru_examples.md) | [Examples](docs/en_examples.md) |
| Maximum deviations and practical accuracy | [Максимальные отклонения](docs/ru_maximum_deviations.md) | [Maximum deviations](docs/en_maximum_deviations.md) |
| Build instructions | [Сборка](docs/ru_build.md) | [Build](docs/en_build.md) |
| Test report and reproducibility | [Испытания](docs/ru_tests.md) | [Tests](docs/en_tests.md) |
| Development history | [История](docs/ru_history.md) | [History](docs/en_history.md) |
| Project layout and contribution style | [Структура](docs/ru_structure.md) | [Structure](docs/en_structure.md) |
| Licensing and limitations | [Выпуск](docs/ru_release.md) | [Release](docs/en_release.md) |

```sh
python tools/download_ephemerides.py --chiron
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

```python
# PYTHONPATH=build:bindings/python
from jpl_ephemeris import ephemeris

engine = ephemeris(["ephemerides/de440s.bsp",
                    "ephemerides/chiron_1850-01-01_2150-01-01.bsp"])
print(engine.calculate("mars", 2451545.0))  # JD TT
print(engine.calculate_selected_json(["venus", "moon", "true_node"], 2451545.0))
print(engine.calculate_all_json(2451545.0))  # all 18 objects
```

Data files are downloaded separately. No Swiss Ephemeris dependency at runtime.
The coefficient table derived from ERFA is covered by its original license in
`licenses/ERFA.txt`. See the licensing notes before public distribution.

## Platform matrix

| Component | Linux x86-64 | Windows x86/x64 | Android (4 ABIs) | Linux x86 / ARM64 |
|---|---|---|---|---|
| C++ / C ABI | `.so` | DLL and import LIB | `.so` | cross-built `.so` |
| CPython | 3.13 `.so` | 3.11–3.14 `.pyd` | — | CPython 3.13 `.so` |
| PHP | standalone PHP 8 | source, 64-bit PHP | — | 32-bit PHP unsupported |

Prebuilt files are under `bin/`; see [build instructions](docs/en_build.md) /
[инструкцию по сборке](docs/ru_build.md) for details. Raw coverage is separate
from the high-level 1500–2700 TT model window; this interval is not a guarantee
of precision.

## License and contact

MIT — copyright 2026 **[DrZimmer](https://github.com/DrZimmer1)**. Closed-source and commercial use permitted with the copyright and permission notices retained; no obligation to disclose application source. [LICENSE](LICENSE) · [NOTICE](NOTICE.txt). Contact: DrZimmer@yandex.ru · [Telegram](https://t.me/DrZimmer).

All four interfaces provide single, full and selected calculations. Both BSPs are required for the complete standard set. A selection without Chiron does not require its kernel.

## Supported body names for selected calculations

The complete one-dimensional array of the 18 accepted names (also the order of a full result):

```json
[
  "sun", "moon", "mercury", "venus",
  "mars", "jupiter", "saturn", "uranus",
  "neptune", "pluto", "chiron", "mean_node",
  "true_node", "mean_lilith", "true_lilith", "interpolated_lilith",
  "mean_south_node", "true_south_node"
]
```

`mean_node` and `true_node` denote the mean and true **north** lunar nodes. South nodes are `mean_south_node` and `true_south_node`. The three Lilith definitions are `mean_lilith`, `true_lilith`, and `interpolated_lilith`. `chiron` requires its own BSP; other points do not require the Chiron file. Names are ASCII, without whitespace, and case-insensitive; output keys are canonical lowercase. Supply 1–18 distinct names. Unknown names reject the entire request. Numeric NAIF IDs are accepted by the low-level single-object interface, not by this array.

Python: `from jpl_ephemeris import BODY_IDS; supported_nodes = list(BODY_IDS)`.
PHP: `$supported_nodes = array_keys(\jpl\ephemeris::BODY_IDS);`.
A machine-readable copy is available in [supported_nodes.json](docs/supported_nodes.json).

For Russian readers: [допустимые имена и примеры](docs/ru_examples.md).

Project: [https://github.com/DrZimmer1/JPL_Ephemeris](https://github.com/DrZimmer1/JPL_Ephemeris).
