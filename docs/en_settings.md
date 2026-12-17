# Calculation settings and reference alignment

Options belong to a context, not a process-wide variable. Record each kernel's name and SHA-256, load order, orientation profile, time scale, options and library version. Never replace kernels halfway through a search; create a new context.

| Option | Default | Purpose |
|---|---:|---|
| `light_time` | true | Iterative light time |
| `solar_deflection` | true | Solar bending |
| `aberration` | true | Relativistic aberration |
| `nutation` | true | True ecliptic of date; false selects mean |
| `slow_step_minutes` | 20 | Derivative half-width for slow objects |
| `fast_step_minutes` | 5 | Derivative half-width for the Moon, true nodes and true Lilith |
| `memory_limit` | 134217728 | Per-kernel buffering threshold in bytes; 0 forces paging |

## Where to configure the engine

- `include/astronomy.hpp`: defaults and public point identifiers. Pass options at context creation instead of editing the source.
- `src/astronomy.cpp`: physical constants, Delaunay arguments, time scale, orientation, apsides and bending models.
- `src/nutation_terms.inc`: 77 IAU 2000B terms; do not edit by hand. `src/solar_mass.inc`: projected polytropic mass table, reproduced by `tools/rebuild_solar_table.py`.
- `include/spk_reader.hpp`: 64 KiB pages, eight pages, 128 MiB buffering threshold. Raising it may exhaust memory with several kernels.
- `bindings/php/`: matching constants and models. After changing tables run `python tools/sync_tables.py` and the parity test.

## Aligning with Swiss Ephemeris

Exact agreement in every digit is not promised. First use DE440s or DE440 BSP and the original `de440.eph` in SWE; call `swe.set_jpl_file('de440.eph')` and `swe.calc(jd_tt, body, swe.FLG_JPLEPH | swe.FLG_SPEED)`. Check the returned `FLG_JPLEPH` bit to prevent a hidden Moshier fallback. Input is TT, not UTC. Use the tropical zodiac, geocentric true ecliptic of date and matching corrections in both implementations. SWE normally uses IAU 2000B nutation; the optional full ERFA build is not identical to that profile.

To isolate effects, disable the corresponding corrections on both sides (`FLG_NOABERR`, `FLG_NOGDEFL`, `FLG_NONUT`; `FLG_TRUEPOS` switches to geometric coordinates with related corrections disabled). For raw vectors use `state()` and compare identical units and numerical TDB epochs. Never compare a barycentric vector with geocentric longitude.

For stations, use the same Richardson derivative, angular unwrapping and step size in both engines. Steps of 10–160 minutes were stable in the sample; reducing the step to seconds amplifies rounding noise. SWE's native speed computation differs.

No single constant can eliminate the interpolated-Lilith difference: its defining model differs. Solar polytropes are approximate, and mean lunar points have independent definitions. Do not fit constants to a comparison table; adopt physically justified models and repeat independent validation. Full results: `en_tests.md`.

## RC2 restrictions

`slow_step_minutes`: 1–160; `fast_step_minutes`: 1–20. Finite numeric values only (not booleans or strings in public Python/PHP wrappers). Four flags must be boolean, C ABI 0/1. `memory_limit` is a nonnegative integer fitting platform size_t; zero selects paged reading. Apparent calculation outside 1500–2700 TT is rejected separately from raw BSP coverage. Preflight includes derivative margin. This is a protective engineering range, not validated accuracy for every date.
