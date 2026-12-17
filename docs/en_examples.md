# Running examples and complete response schema

`calculate()` returns one object, `calculate_all()` returns the mapping of all 18 built-in objects, and `calculate_all_json()` returns the same mapping as a JSON string. Actual Linux x86-64 output, IAU2006/2000B, DE440s and the separate Chiron BSP, at JD TT 2451545.0 (2000-01-01 12:00 TT, not UTC).

## Preparation

```sh
python tools/download_ephemerides.py --chiron
```

Exact numerical reproduction requires the hashes in `results/current/environment.json`; a new Horizons request may change Chiron’s orbit solution. Compatible files suffice for exploring the schema. Select binaries by OS, architecture and Python ABI (see [build](en_build.md)).

## Python

```sh
PYTHONPATH=bin/linux-x86_64 python examples/full_python.py ephemerides
```

```powershell
$env:PYTHONPATH = "$PWD/bin/windows/x64/cp313"
python examples/full_python.py ephemerides
```

```python
from jpl_ephemeris import ephemeris
engine = ephemeris(["ephemerides/de440s.bsp",
                    "ephemerides/chiron_1850-01-01_2150-01-01.bsp"])
print(engine.calculate("venus", 2451545.0))
print(engine.calculate_all_json(2451545.0))
```

## Full example output

```json
{
  "jd_tt": 2451545.0,
  "orientation_model": "IAU2006/2000B",
  "objects": {
    "sun": {
      "longitude": 280.36816537685814,
      "latitude": 0.00022740705197255243,
      "declination": -23.032489058347103,
      "speed": 1.019433568474415,
      "retrograde": false
    },
    "moon": {
      "longitude": 223.3148701104631,
      "latitude": 5.170871911005758,
      "declination": -10.897906408871657,
      "speed": 12.02143395669254,
      "retrograde": false
    },
    "mercury": {
      "longitude": 271.88812718984553,
      "latitude": -0.9947565627312371,
      "declination": -24.41884595940527,
      "speed": 1.5562515086418787,
      "retrograde": false
    },
    "venus": {
      "longitude": 241.5648950372927,
      "latitude": 2.06636984319388,
      "declination": -18.44871957145309,
      "speed": 1.2090414297720442,
      "retrograde": false
    },
    "mars": {
      "longitude": 327.9627294410282,
      "latitude": -1.0677945845948267,
      "declination": -13.182689455936455,
      "speed": 0.7756736057514733,
      "retrograde": false
    },
    "jupiter": {
      "longitude": 25.253057017963364,
      "latitude": -1.2621917169473815,
      "declination": 8.59424929309548,
      "speed": 0.04075875948476936,
      "retrograde": false
    },
    "saturn": {
      "longitude": 40.39567798814334,
      "latitude": -2.444858168541395,
      "declination": 12.614765635703632,
      "speed": -0.01994633600074814,
      "retrograde": true
    },
    "uranus": {
      "longitude": 314.80915049963744,
      "latitude": -0.6583350406102049,
      "declination": -17.02033948218038,
      "speed": 0.050343266914149316,
      "retrograde": false
    },
    "neptune": {
      "longitude": 303.1929869438748,
      "latitude": 0.2349920136367387,
      "declination": -19.2132464838744,
      "speed": 0.03557010084192346,
      "retrograde": false
    },
    "pluto": {
      "longitude": 251.45475334370607,
      "latitude": 10.855230539514602,
      "declination": -11.394293228194034,
      "speed": 0.03515363533019483,
      "retrograde": false
    },
    "chiron": {
      "longitude": 251.61753818911964,
      "latitude": 4.071694133094285,
      "declination": -18.140972986190476,
      "speed": 0.1143076508531901,
      "retrograde": false
    },
    "mean_node": {
      "longitude": 125.0406851033642,
      "latitude": 0.0,
      "declination": 19.005366495641688,
      "speed": -0.05295179725973765,
      "retrograde": true
    },
    "true_node": {
      "longitude": 123.95406341841014,
      "latitude": 0.0,
      "declination": 19.264465842424315,
      "speed": -0.054726650419130024,
      "retrograde": true
    },
    "mean_lilith": {
      "longitude": 263.46425057538215,
      "latitude": 3.419723149743491,
      "declination": -19.86068147668319,
      "speed": 0.11132770880931585,
      "retrograde": false
    },
    "true_lilith": {
      "longitude": 252.99420880467724,
      "latitude": 4.074648693880336,
      "declination": -18.312813963928477,
      "speed": 1.6376213932213937,
      "retrograde": false
    },
    "interpolated_lilith": {
      "longitude": 259.1670065611501,
      "latitude": 3.6877309001744774,
      "declination": -19.319904866329296,
      "speed": -0.023294466655599286,
      "retrograde": true
    },
    "mean_south_node": {
      "longitude": 305.0406851033642,
      "latitude": -0.0,
      "declination": -19.005366495641688,
      "speed": -0.052951797262466134,
      "retrograde": true
    },
    "true_south_node": {
      "longitude": 303.95406341841016,
      "latitude": -0.0,
      "declination": -19.264465842424315,
      "speed": -0.054726650420494266,
      "retrograde": true
    }
  },
  "earth_state_et_0": [
    -27566740.482806046,
    132361381.15354352,
    57418653.28625132,
    -29.78494749849545,
    -5.029753814914289,
    -2.1806450690318697
  ]
}
```

The `jd_tt`, `orientation_model`, `objects` and `earth_state_et_0` keys are added by the example. Each `calculate()` returns just the five object fields. `state(399, 0.0)` returns x, y, z, vx, vy, vz in km and km/s, barycentric ICRS/J2000, at TDB seconds from J2000. This is distinct from geocentric longitude.

## Fields and units

| Field | Type | Meaning |
|---|---|---|
| `longitude` | float | Tropical geocentric longitude, degrees [0, 360) |
| `latitude` | float | Ecliptic latitude, degrees |
| `declination` | float | Equatorial declination, degrees |
| `speed` | float | Signed longitude derivative, degrees/day |
| `retrograde` | bool | `speed < 0`; integer 0/1 in C ABI |

## Object identifiers

| Python/PHP name | C/C++ ID | Object |
|---|---:|---|
| `sun` | 10 | Sun |
| `moon` | 301 | Moon |
| `mercury` | 199 | Mercury |
| `venus` | 299 | Venus |
| `mars` | 4 | Mars |
| `jupiter` | 5 | Jupiter |
| `saturn` | 6 | Saturn |
| `uranus` | 7 | Uranus |
| `neptune` | 8 | Neptune |
| `pluto` | 9 | Pluto |
| `chiron` | 20002060 | Chiron |
| `mean_node` | -1 | Mean north node |
| `true_node` | -2 | True north node |
| `mean_lilith` | -3 | Mean Lilith |
| `true_lilith` | -4 | True Lilith |
| `interpolated_lilith` | -5 | Interpolated Lilith |
| `mean_south_node` | -6 | Mean south node |
| `true_south_node` | -7 | True south node |

Outer-planet system barycentres are used. Chiron requires a separate BSP; Earth is available as raw state (NAIF 399), not a built-in geocentric object. Extra physical bodies can be requested by NAIF ID if supported segments and the centre chain are present. Houses, ASC, aspects, signs, time zones and interpretations are not returned.

## PHP

```sh
php examples/full_php.php ephemerides
```

```php
<?php
require_once __DIR__ . "/bindings/php/jpl_ephemeris.php";
$engine = new \jpl\ephemeris([
    __DIR__ . "/ephemerides/de440s.bsp",
    __DIR__ . "/ephemerides/chiron_1850-01-01_2150-01-01.bsp",
]);
header("Content-Type: application/json; charset=UTF-8");
echo $engine->calculate_all_json(2451545.0);
```

CLI is for demonstration only; a hosted PHP application can call these methods without `exec` or FFI. The full example emits the same fields.

## C and C++

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
cc -Iinclude examples/full_c.c -Lbuild -ljpl_ephemeris -o full_c
LD_LIBRARY_PATH=build ./full_c ephemerides/de440s.bsp ephemerides/chiron_1850-01-01_2150-01-01.bsp
c++ -std=c++17 -Iinclude examples/full_cpp.cpp build/libjpl_core.a -pthread -o full_cpp
./full_cpp ephemerides/de440s.bsp ephemerides/chiron_1850-01-01_2150-01-01.bsp
```

TSV header and first record (all 18 records in the files below):

```text
body	longitude	latitude	declination	speed	retrograde
sun	280.36816537685814	0.00022740705197255243	-23.032489058347103	1.0194335684744149	0
```

`jpl_calculate()` fills `jpl_coordinates` and returns status 0/1/2, not JSON. C++ returns a coordinates structure. Destroy C contexts with `jpl_destroy()`.

## Preflight and coverage errors

```python
engine.require_calculation_coverage("venus", 2451545.0, 2451546.0)
incomplete = ephemeris(["ephemerides/de440s.bsp"])
try:
    incomplete.require_calculation_coverage("chiron", 2451545.0, 2451546.0)
except LookupError as error:
    print(type(error).__name__, str(error))
```

With DE440s alone, Chiron preflight raises `LookupError`. PHP throws an exception; C ABI returns `JPL_NO_COVERAGE` (2), with text via `jpl_last_error()`. Do not replace failures with zero coordinates.

Actual coverage-error output:

```text
LookupError no SPK coverage for target 20002060 at ET -87600.000083
```

## Actual output files

- [python_full.json](../results/examples/python_full.json)
- [php_full.json](../results/examples/php_full.json)
- [c_full.tsv](../results/examples/c_full.tsv)
- [cpp_full.tsv](../results/examples/cpp_full.tsv)


## RC3 full and selected requests

```python
nodes = ["venus", "moon", "true_node"]
print(engine.calculate_selected_json(nodes, 2448778.920812315))
print(engine.calculate_all_json(2448778.920812315))
```

```php
$nodes = ["venus", "moon", "true_node"];
echo $engine->calculate_selected_json($nodes, 2448778.920812315);
echo $engine->calculate_all_json(2448778.920812315);
```

Actual selected response from Linux RC3 (JD TT 2448778.920812315):

```json
{
  "venus": {
    "longitude": 72.73696790079127,
    "latitude": -0.17333477432458977,
    "declination": 22.15386844417055,
    "speed": 1.2285409131655276,
    "retrograde": false
  },
  "moon": {
    "longitude": 132.38812097647386,
    "latitude": -3.5095376599160555,
    "declination": 13.715048740400528,
    "speed": 14.465142692946385,
    "retrograde": false
  },
  "true_node": {
    "longitude": 270.7275349981742,
    "latitude": 0,
    "declination": -23.438221169452095,
    "speed": 0.01882088613587766,
    "retrograde": false
  }
}
```

C and C++ also support full and selected arrays/JSON; see [batch API](en_batch_api.md) and `examples/selected_*`.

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

## PHP hosting demo

Ready-to-upload archive for checking standalone PHP on ordinary shared hosting: [examples/JPL_PHP_HOSTING_DEMO_RC3.zip](../examples/JPL_PHP_HOSTING_DEMO_RC3.zip). It contains `test.php`, `all.php`, `selected.php`, the required BSP files, expected response examples and the short `README_RU.txt` guide.
