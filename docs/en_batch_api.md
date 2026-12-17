# Batch API 0.1.2 RC3

Five operations: `calculate` (single), `calculate_all` / `calculate_all_json` (full catalogue), `calculate_selected` / `calculate_selected_json` (selected bodies). High-level time is JD TT, not Unix time. Each record has `longitude`, `latitude`, `declination` (degrees), `speed` (degrees/day), `retrograde` (boolean). Geocentric tropical coordinates; no houses or aspects.

PHP and Python: `engine.calculate_selected(['venus', 'moon', 'true_node'], jd_tt)` (use `$engine->` in PHP); JSON uses `calculate_selected_json` with identical arguments. Full methods take only the date. PHP requires an indexed list, Python a list/tuple. Supply 1–18 unique ASCII names, case insensitive, no whitespace or unknown names. Result keys are canonical lowercase and follow the input order. The 18 names are sun, moon, mercury, venus, mars, jupiter, saturn, uranus, neptune, pluto, chiron, mean_node, true_node, mean_lilith, true_lilith, interpolated_lilith, mean_south_node, true_south_node. Only selected objects are computed, including their necessary dependencies. No Chiron file is needed unless Chiron is requested. Full requests require both files. Conservative coverage validation precedes computation; failure never publishes a partial result.

C++: `engine.calculate_selected(jd_tt, {"venus", "moon", "true_node"})` returns `coordinate_batch`, a vector of `named_coordinates` (`name`, `value`). `calculate_selected_json` returns `std::string`. Full methods take only `jd_tt`. `name` points to the static catalogue; do not free it. Exceptions indicate failure.

C ABI: `jpl_calculate_selected(ctx, jd_tt, names, count, output, capacity)` writes caller-allocated `jpl_named_coordinates` on success. `jpl_calculate_all(ctx, jd_tt, output, capacity)` requires capacity >= `JPL_STANDARD_BODY_COUNT`. For JSON call `jpl_calculate_selected_json(ctx, jd_tt, names, count, &json)` or `jpl_calculate_all_json(ctx, jd_tt, &json)` with `char* json = NULL`. Release with `jpl_free_json(json)` from the allocating library. Never use another allocator. Array and pointer slot remain unchanged on error. Names in structured output are borrowed static strings valid until module unload. Status and `jpl_last_error()` are unchanged. ABI 1 is additively extended by five exports; old binaries lack those exports, and C++ consumers should rebuild against new headers.

Runnable examples: `examples/selected_*`. Tests: `tests/acceptance/check_batch.py`, `tests/selected_api.php`, `tests/acceptance/android/native_acceptance.cpp`.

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
