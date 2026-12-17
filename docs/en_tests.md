# Validation and reproducibility

These are results from the IAU 2006/2000B build. Interpolation error is not the absolute physical uncertainty of an orbit. PASS refers to the tested sample.

## 1. SPK / NumPy

Independent NumPy interpolation from raw coefficients; random epochs, record seams and file boundaries. Maximum Euclidean vector error.

| BSP | States | Δr, mm | Δv, m/s | Coverage |
|---|---:|---:|---:|---:|
| de432s | 15,386 | 0.476837 | 2.200e-11 | 42 |
| de440s | 15,470 | 0.476837 | 2.177e-11 | 42 |
| de440 | 15,512 | 0.476837 | 2.139e-11 | 42 |
| de442s | 15,288 | 0.476837 | 2.161e-11 | 42 |

61,656 states and 168 coverage checks. Paged and buffered results are bit-identical. DE440/DE440s: 28,028/28,042 bit-identical; the other 14 are at the short kernel endpoint, maximum component difference 0.477 mm. Synthetic Type 3, big-endian, missing centre, gaps, cycles, invalid header, unsupported frame and addresses beyond 2 GiB: PASS. C ABI and preflight: PASS.

## 2. DE440 / Swiss Ephemeris

2,133 dates, 15 targets, 31,995 comparisons. SWE 2.10.03, original `de440.eph`, JPLEPH flag verified. Absolute circular longitude errors, absolute latitude and speed errors; arcseconds and arcseconds/day.

| Target | Δλ max | Δλ P95 | Δβ max | Δv max | Retro ≠ |
|---|---:|---:|---:|---:|---:|
| sun | 0.001802 | 0.001102 | 0.000971 | 0.002153 | 0 |
| moon | 0.003192 | 0.002009 | 0.001125 | 0.274276 | 0 |
| mercury | 0.001813 | 0.001103 | 0.000988 | 0.038028 | 0 |
| venus | 0.001796 | 0.001102 | 0.000989 | 0.010535 | 0 |
| mars | 0.001748 | 0.001084 | 0.000993 | 0.007252 | 0 |
| jupiter | 0.001766 | 0.001092 | 0.000962 | 0.002014 | 0 |
| saturn | 0.001776 | 0.001091 | 0.000944 | 0.003514 | 0 |
| uranus | 0.001779 | 0.001093 | 0.000866 | 0.001376 | 0 |
| neptune | 0.001764 | 0.001087 | 0.000579 | 0.002448 | 0 |
| pluto | 0.001559 | 0.001024 | 0.000610 | 0.025509 | 0 |
| mean_node | 0.324029 | 0.287155 | 0.000000 | 0.000708 | 0 |
| true_node | 0.021236 | 0.011228 | 0.000000 | 0.003975 | 0 |
| mean_lilith | 0.355296 | 0.316423 | 0.008528 | 0.007185 | 0 |
| true_lilith | 0.525640 | 0.322429 | 0.046163 | 0.152838 | 0 |
| interpolated_lilith | 1660.855626 | 890.585971 | 167.560790 | 261.538260 | 38 |

Interpolated Lilith is a different model, up to 27.68 arcmin and 38 speed-sign mismatches. This is not equivalence. The main sample does not cover all solar conjunctions; a targeted dense test follows.

## 3. Stations

71 events in 2024–2027, 568 convergence comparisons. Maximum and median timing change relative to the 20-minute half-width, seconds. Numerical stability, not absolute event accuracy.

| h, min | max, s | P95, s | median, s |
|---:|---:|---:|---:|
| 1 | 0.059555 | 0.008416 | 0.001416 |
| 2 | 0.020429 | 0.009303 | 0.000906 |
| 5 | 0.009892 | 0.002363 | 0.000309 |
| 10 | 0.002253 | 0.001877 | 0.000218 |
| 20 | 0.000000 | 0.000000 | 0.000000 |
| 40 | 0.004438 | 0.000592 | 0.000106 |
| 80 | 0.003899 | 0.000600 | 0.000072 |
| 160 | 0.003783 | 0.000661 | 0.000116 |

With identical derivatives in both engines: maximum 0.164 s, median 0.014 s; without nutation maximum 0.207 s. This is not a comparison against native SWE speed. The earlier full nutation model differed by tens of seconds; the truncated profile agrees better with SWE but is not thereby more physically accurate. Near a station, Δt ≈ −Δv/a: small acceleration amplifies timing differences.

## 4. Solar occultations

| Target | Samples | Inside disk | Δλ max, ″ | Δv max, ″/day |
|---|---:|---:|---:|---:|
| venus | 577 | 317 | 0.281698 | 4.076420 |
| saturn | 577 | 90 | 0.312571 | 12.862119 |

Dense sample: 1,154 calculations. The polytrope differs from the SWE model; maximum 0.313″. Objects behind the opaque solar disk are not visible optically.

## 5. Chiron and lunar points

Chiron: 7,272 Type 21 anchor states; maximum 3.947 cm and 1.044×10⁻⁶ m/s. 640 finite-difference checks, maximum 2.296×10⁻⁵ m/s. This validates the BSP, not independent Horizons coordinates. NumPy/SciPy: 300 checks each of true node, osculating apogee and interpolated apogee at actual radial maxima, without nutation.

| Check | max | P95 |
|---|---:|---:|
| true_node | 2.046363e-08 | 4.092726e-10 |
| true_lilith | 8.103598e-08 | 3.274181e-09 |
| interpolated_lilith_at_apogee | 1.982037e-04 | 1.557837e-04 |
| speed_change_deg_day | 1.025024e-05 | 9.153755e-06 |

First three rows are arcseconds. Last is the speed change in degrees/day across ±1 minute around an apogee; it does not prove continuity by itself. C² continuity follows from the polynomial construction.

## 6. PHP ↔ C++

200 dates, 2,400 raw states and 3,600 points. Maximum differences: position component 0.0596 mm, velocity 1.11×10⁻¹³ m/s; angles 8.88×10⁻¹⁶°, longitude rate 0°/day, retrograde mismatches 0. This is implementation parity for matching models, not independent accuracy.

## 7. Reproduction

Data: four NASA BSPs, separate Chiron file covering 1850-01-01 to 2150-01-01, and `de440.eph` for SWE. Hashes and versions: `results/current/environment.json`. NumPy, SciPy, pyswisseph and PHP CLI are QA-only dependencies. Run from the repository root on Linux:

```sh
python -m pip install -r requirements-qa.txt
export PYTHONPATH=bin/linux-x86_64
python tests/smoke.py --library bin/linux-x86_64/libjpl_ephemeris.so --sparse
python tests/preflight.py ephemerides
python tests/reader_matrix.py ephemerides results/reproduced
python tests/compare_php.py ephemerides results/reproduced
python tests/compare_swe.py ephemerides results/reproduced
python tests/lunar_and_chiron.py ephemerides results/reproduced
python tests/solar_dense.py ephemerides results/reproduced
python tools/sync_tables.py --check
```

CSV files contain individual comparisons; JSON files hold summaries. The sparse test creates a logical file larger than 2 GiB: run only on a filesystem supporting sparse files. Raw JPL data are not distributed here. Synthetic tests exercise contract/errors, NumPy/SciPy numerical implementation, SWE model agreement, and PHP portability.

## 8. Scope and limitations

The checks cover Linux x86-64 (CPython 3.13, PHP 8.4) and Windows x86/x64 (CPython 3.11–3.14); Linux i686/ARM64 and Android builds are verified statically. Real shared hosting and historical multi-part files require separate validation. Tests do not replace a full security assessment, exhaustive event testing or validation of future BSPs. Results from other JPL families cannot automatically be treated as DE440 results.

For the native batch API: Windows — 123,840 field comparisons, 13,824 original fixture comparisons and 1,056 error checks (16 runs); Linux x86-64 and ERFA — 7,740 field comparisons and 66 error checks each; PHP/Python — 375 selected-response comparisons. The full RC2 scientific set was not rerun in this version.
