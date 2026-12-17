# Library interfaces

High-level input is Julian date TT. Low-level `state` accepts TDB seconds from J2000 (JD 2451545.0). The calling application handles UTC, calendars, time zones and historical ΔT. Output fields: `longitude`, `latitude`, `declination` in degrees; `speed` in degrees/day; `retrograde` is true for negative speed. Raw positions and velocities are barycentric ICRS/J2000 in km and km/s.

## Python

```python
from jpl_ephemeris import ephemeris

engine = ephemeris(['ephemerides/de440s.bsp',
                    'ephemerides/chiron_1850-01-01_2150-01-01.bsp'])
engine.require_calculation_coverage('venus', 2461041.5, 2461318.5)
print(engine.calculate('venus', 2451545.0))
print(engine.calculate_all_json(2451545.0))
print(engine.state(399, 0.0))
print(engine.orientation_model())
```

`LookupError` indicates missing coverage, `RuntimeError` a format or calculation error. `load(path)` appends a file rather than clearing the context; the last matching segment wins. Create a fresh instance when switching ephemeris families.

## PHP

```php
<?php
require_once __DIR__ . '/bindings/php/jpl_ephemeris.php';
$engine = new \jpl\ephemeris([
    __DIR__ . '/ephemerides/de440s.bsp',
    __DIR__ . '/ephemerides/chiron_1850-01-01_2150-01-01.bsp',
]);
$engine->require_calculation_coverage('venus', 2461041.5, 2461318.5);
echo $engine->calculate_all_json(2451545.0);
```

Pass options as an associative array in the second argument. Keep data outside the web document root. PHP always uses paging; the context `memory_limit` option belongs to C++ and Python only. Catch exceptions and avoid exposing file paths to clients.

## C++

```cpp
#include "astronomy.hpp"

int main() {
    jpl::ephemeris data;
    data.load("ephemerides/de440s.bsp");
    jpl::astronomy engine(data);
    engine.require_coverage(2451545.0, 2451546.0, 299);
    const auto venus = engine.calculate(2451545.0, 299);
    return venus.retrograde ? 1 : 0;
}
```


## C ABI

Header `include/jpl_c.h`: `jpl_create(NULL)` creates a default context; `jpl_load`, `jpl_state`, `jpl_require_coverage`, `jpl_require_calculation_coverage`, `jpl_calculate`, `jpl_destroy`. Return 0 means success, 2 missing coverage, 1 another error. `jpl_last_error()` returns a thread-local error message; copy it before the next call. The caller owns the context. Do not destroy it while a call is running.

## Identifiers

Sun 10, Moon 301, Mercury 199, Venus 299, Mars 4, Jupiter 5, Saturn 6, Uranus 7, Neptune 8, Pluto 9, Chiron 20002060. Outer planets use planetary-system barycentres as supplied in standard planetary BSPs. Mean/true north nodes -1/-2, mean/true/interpolated Lilith -3/-4/-5, south nodes -6/-7. For arbitrary physical bodies pass the NAIF ID if its centre chain is available. Nodes and Lilith are mathematical points, not valid `state()` targets.

`astronomy` takes a catalog snapshot backed by shared immutable readers. Do not create a snapshot concurrently with `load()` on the original catalog. C ABI `jpl_load()` replaces the snapshot transactionally; `jpl_abi_version()` returns 1, Windows cdecl. Boolean options are strict. The apparent model is guarded to 1500–2700 TT; raw states remain unrestricted.

Full examples of all 18 objects, five fields and raw vectors: [examples](en_examples.md).


## Batch requests

All four interfaces support full and selected requests. Five C ABI exports are added without changing existing signatures. See [batch API](en_batch_api.md) for contracts, memory ownership and examples.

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
A machine-readable copy is available in [supported_nodes.json](supported_nodes.json).
