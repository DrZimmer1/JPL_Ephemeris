# Overview and quick start

JPL Ephemeris is a low-level astronomy library. It does not contain chart interpretations, astrological rules, houses, personal charts, a timezone database or event-search logic. Inputs are NASA/JPL kernels and numerical epochs; outputs are state vectors or geocentric angles, longitudinal speed and direction of motion. After data acquisition, calculation is offline.

| Component | Capabilities |
|---|---|
| SPK | DAF Types 2, 3, 21; frame 1 (J2000); BIG-IEEE/LTL-IEEE |
| Kernels | One or more BSP files; later-loaded segments take priority |
| Bodies | Sun, Moon, Mercury–Pluto, Chiron with a separate kernel; arbitrary supported NAIF ID |
| Lunar points | Mean/true ascending and descending nodes; mean, osculating and interpolated Lilith |
| Light | Iterated light time, aberration, solar deflection and an interior mass model |
| Orientation | IAU 2006 + IAU 2000B by default; optional IAU 2006/2000A via ERFA (C++) |
| Results | Longitude, latitude, declination, longitudinal speed in degrees/day and retrograde flag |
| Interfaces | C++17, C ABI, CPython and standalone PHP 8 |
| Diagnostics | Interval preflight, coverage errors, catalogue and downloader |

## Data location

By convention, put kernels in `ephemerides/` at the repository root. This is a regular data directory, not part of the executable engine. Absolute paths elsewhere work as well. BSP files are not shipped in the repository. Use the [official NAIF directory](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/) and its [checksums](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/aa_checksums.txt). Request Chiron separately via [Horizons](https://ssd-api.jpl.nasa.gov/doc/horizons.html).

```sh
python tools/download_ephemerides.py --chiron
python tools/download_ephemerides.py --file de442s.bsp
python tools/catalog.py 762 1762
```

The downloader checks the header, known length and published MD5 for the four tested DE files, and computes SHA-256. Manually check official MD5 for untested files. It does not download every package by default. Network download was not exercised in this environment; verification of existing files passed.

## Choosing a data package

Choose coverage for the task rather than treating size as a quality tier. A compact file serves near-future event searches; DE440 supports several centuries; long kernels are needed for millennia of historical research. These conservative full astronomical years are advisory; read exact TDB segment boundaries from the files. Year zero is 1 BCE.

| Package (official link) | Full years | Size, MiB | Reader status |
|---|---:|---:|---|
| [DE432s](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de432s.bsp) | 1950–2049 | 10.39 | PASS |
| [DE440s](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de440s.bsp) | 1850–2149 | 31.21 | PASS |
| [DE442s](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de442s.bsp) | 1850–2149 | 31.19 | PASS |
| [DE430](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de430.bsp) | 1550–2649 | 114.19 | pending |
| [DE440](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de440.bsp) | 1550–2649 | 114.25 | PASS |
| [DE442](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de442.bsp) | 1550–2649 | 114.22 | pending |
| [DE431-1](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de431_part-1.bsp), [DE431-2](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de431_part-2.bsp) | −13199–17190 together | ≈3155 | pending |
| [DE441-1](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de441_part-1.bsp), [DE441-2](https://naif.jpl.nasa.gov/pub/naif/generic_kernels/spk/planets/de441_part-2.bsp) | −13199–17190 together | ≈3155 | pending |

DE442 is a newer model published by NAIF, with additional observations including Uranus. DE442s has passed reader tests. DE440 and DE440s contain the same model over their common interval; nearly all tested state vectors agree bit-for-bit. DE441 targets long timespans, not necessarily higher accuracy in the modern era.

**Historical coverage is not historical accuracy.** The reader works with TDB ET, but the high-level IAU 2006 orientation is not a validated long-term model over tens of millennia. ΔT, UT1, calendar transitions and houses are external concerns. IAU 2000B primarily targets contemporary epochs (roughly 1900–2100 for its nominal milliarcsecond nutation accuracy).

## Switching packages

```python
from jpl_ephemeris import ephemeris
compact = ephemeris(['ephemerides/de440s.bsp'])
extended = ephemeris(['ephemerides/de440.bsp'])
extended.load('ephemerides/chiron_1850-01-01_2150-01-01.bsp')
extended.require_calculation_coverage('chiron', 2451545.0, 2451546.0)
print(extended.calculate('chiron', 2451545.0))
```

Pass both parts of a multipart family in the same list. Prefer a fresh context for each family; do not replace the contents of a file while it is open. Original JPL `.eph` and Swiss `.se1` are not SPK; `de440.eph` is needed only by the SWE reference test. Coverage failure reports body ID and ET. `tools/catalog.py` recommends concrete planetary files for a requested year range. Small bodies need independent coverage, and interpolated Lilith requires nearby apogees. Catalogue recommendations do not guarantee either.

## Memory

C++ loads small files (up to 128 MiB by default) into memory and reads large files through a 512 KiB cache per file. PHP always reads blocks. Four real planetary packages plus a synthetic address beyond 2 GiB are sufficient for the initial compatibility matrix. Claim support for specific large historical files only after testing those files themselves.

Prebuilt Android `.so`: four ABIs, API 24; build commands are in the [build guide](en_build.md).

All interfaces support single, selected and full calculations. See the [batch API](en_batch_api.md) and [supported names](supported_nodes.json).
