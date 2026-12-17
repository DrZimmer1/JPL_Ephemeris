# Algorithms and ephemeris internals

## 1. Kernels do not store ready-made longitudes

DE is a numerical planetary model; SPK delivers state data; DAF is the array container. The initial problem is Cartesian inertial position and velocity, not zodiac signs.

```text
 DAF file record (1024 bytes)
          |
          v
 summary records ---> target / center / frame / type / ET / addresses
          |
          v
 polynomial or MDA record ---> local (r, v)
          |
          +-- center chain ---> barycentric (r, v)
                                    |
              +---------------------+-----------------------+
              |                                             |
       apparent physical body                         lunar geometry
              |                                             |
    light time -> deflection -> aberration           node / apsis
              |                                             |
              +----------> ecliptic of date <---------------+
                                   |
                         angles and derivatives
```

The DAF header provides byte order, double/integer summary dimensions and the first summary record. Each summary holds ET bounds, target/center IDs, frame, type and first/last addresses. Addresses are one-based eight-byte words: `(address - 1) * 8`. The reader checks size, finite values, directory cycles, addresses and center chains. Only inertial frame 1 is supported. Unknown segment types and frames are rejected when selected.

## 2. Type 2: Chebyshev position and velocity

Four trailing fields are INIT, INTLEN, RSIZE, N. Select a record by epoch; at the final epoch clamp the index to N−1. Each record contains MID, RADIUS and three equal coefficient arrays. Normalize time with `u=(ET-MID)/RADIUS`. Each component is `sum(c[k]*T_k(u))`. Clenshaw backward recurrence evaluates the series and its analytically differentiated recurrence. Divide the derivative by RADIUS for km/s; no finite difference is needed for raw Cartesian velocity.

Type 3 contains six coefficient sets. The last three explicitly encode velocity and must not be replaced by the derivative of the position series. Actual planetary kernels in the test matrix use Type 2; Type 3 was validated synthetically. At a shared boundary different records may be selected in short and long kernels; state continuity is checked numerically.

## 3. Type 21: extended modified divided differences

Horizons returned a different format for Chiron: variable steps, reference state, acceleration differences and separate orders per axis. The segment trailer contains maximum dimension and record count, plus the epochs and directory. Binary search finds the first ending epoch not earlier than the requested time. A record has `4*dimension+11` words.

Rather than porting another library's recurrence, convert the differences into a Newton polynomial basis on a normalized interval. A basis polynomial `P_j(u)` contributes `integral_0^1 P_j(u) du` to velocity and `integral_0^1 (1-u) P_j(u) du` to position. A coefficient of `u^k` contributes `1/(k+1)` and `1/((k+1)(k+2))`. Multiplying by physical h and h² and adding the reference state restores the state vector. C++ accumulates in long double; PHP uses double. This was the most involved decoding task: record selection, orders, normalization, bounds and continuity. Comparing 7272 stored reference states is not independent orbit truth, but is effective for finding indexing and interpolation errors.

## 4. Center chains

Moon and Earth may be relative to the Earth–Moon barycenter, which in turn is relative to the solar-system barycenter. Recursive state addition resolves coordinates to ID 0. Subtract two resolved states for a relative state. Later files and later segments take precedence. Avoid accidental mixing of planetary models; supplemental kernels are appropriate when all required centers exist.

## 5. Time and apparent direction

ET means TDB seconds since J2000. The high-level API takes JD TT. TT→TDB uses a two-term periodic approximation; UTC, UT1, calendar conversion and EOP are outside the project. For geocentric reception take Earth's state at the reception epoch and iterate `t_emit=t_recv-|r_body(t_emit)-r_earth(t_recv)|/c`, up to eight iterations with a 1 μs stopping criterion. This is a numerical criterion, not a physical accuracy guarantee.

First-order solar deflection accounts for finite source distance. Exterior rays use a point mass; the interior formal model uses projected cylindrical mass from an n=3 Lane–Emden polytrope. A table of 256 cubic polynomials represents `M_proj(b)/(M*b²)` and has a finite central limit. The Sun is opaque: apparent coordinates behind its disc are formal, not directly observed in visible light. A polytrope is not the full physical solar density model. `tools/rebuild_solar_table.py` integrates the differential equation; `tools/sync_tables.py` copies numerical tables to PHP.

Aberration transforms the unit direction using observer velocity and the relativistic factor `sqrt(1-beta²)`. Fukushima–Williams IAU 2006 angles and nutation orient the result. The built-in model uses 77 IAU 2000B terms with published ERFA coefficients and fixed planetary offsets. The optional native build uses `eraNut06a` for full IAU 2000A adjusted to IAU 2006; PHP implements only 2000B. The direction yields longitude, latitude and declination. Longitude is normalized to [0,360) and all returned angles are degrees.

Not implemented: topocentric parallax, refraction, multi-body deflection, Shapiro delay, polar motion, long-term historical precession and current EOP. These effects need separate consideration for precision observational astronomy.

## 6. Lunar points

The true ascending node follows `h=r×v`; in the mean ecliptic its vector is `(-h_y,h_x,0)`. The descending node is the opposite. The osculating apogee is opposite the eccentricity vector `e=(v×h)/μ-r/|r|`, with μ the combined Earth–Moon GM. These are instantaneous two-body elements, not physical bodies.

Mean points use IERS 2010 Delaunay arguments. Ω is the mean node; F−l+180° is the apogee direction in the mean orbital plane, inclined by 5.1453964° before projection. Nutation follows the selected orientation. Mean points do not themselves require BSP; their analytical models have separate accuracy limits.

Interpolated Lilith: find radial velocity zeros `r·v/|r|` with a positive-to-negative crossing using a one-day grid and bisection. Take four surrounding real apogees, unwrap longitude, calculate shared slopes and curvatures using three points, then construct a quintic between the inner knots matching position and first and second derivatives at both ends. The unwrapped angle curve is C². Cache the current four apogees. Between physical maxima there is no unique observed interpolated point. SWE uses a different definition; exact agreement is not claimed.

## 7. Speed and stations

Apparent angular derivatives include center motion, frame rotation and light corrections. A fourth-order Richardson scheme avoids differentiating all components by hand:

```
D(h) = wrap(lambda(t+h)-lambda(t-h)) / (2h)
v    = (4*D(h/2)-D(h))/3
```

The implementation uses actual representable JD intervals and their squared ratio. Defaults are 5 minutes for the Moon, true nodes and true Lilith, and 20 minutes for other targets, tested on planetary stations. `retrograde = speed < 0`. Near zero, sign is sensitive to small velocity differences. For angular acceleration a, `delta_t ≈ -delta_v/a` locally. Slow bodies may exhibit larger station-time offsets even with tiny angular differences. Internal step convergence and agreement with a second engine are different measurements.

## References

- [NAIF DAF required reading](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/daf.html), [SPK required reading](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/spk.html), [NAIF IDs](https://naif.jpl.nasa.gov/pub/naif/toolkit_docs/C/req/naif_ids.html).
- [IERS Conventions 2010](https://iers-conventions.obspm.fr/2010officialinfo.php), chapter 5.
- [ERFA 2.0.1: nut00b.c](https://github.com/liberfa/erfa/blob/v2.0.1/src/nut00b.c), [pfw06.c](https://github.com/liberfa/erfa/blob/v2.0.1/src/pfw06.c), [nut06a.c](https://github.com/liberfa/erfa/blob/v2.0.1/src/nut06a.c). Published 2000B numerical coefficients retain their original license; the calculation implementation is separate.
- [JPL Horizons API](https://ssd-api.jpl.nasa.gov/doc/horizons.html); [Swiss Ephemeris documentation](https://www.astro.com/swisseph/swisseph.htm) for comparison flags and interpretation, not a runtime component.

## Type 21 record word map

Offsets are zero-based within a record. D is maximum difference-array dimension (penultimate segment word); N is record count (last word).

| Offset | Contents |
|---|---|
| 0 | Reference epoch |
| 1 … D | Step array |
| D+1 … D+6 | Interleaved positions and velocities |
| D+7 … 4D+6 | Three D-element divided-difference arrays |
| 4D+7 | Maximum order |
| 4D+8 … 4D+10 | Per-axis orders |

N records are followed by N record-end epochs, floor(N/100) directory words and D, N. The reader binary-searches the complete epoch sequence. This is the implemented Type 21 layout, not a universal DAF layout. Anchor and derivative tests do not replace an independent CSPICE/Horizons inter-anchor comparison.

RC2 guards apparent coordinates to 1500–2700 TT; historical raw vectors remain available within kernel coverage. The guard does not certify orientation accuracy throughout that interval.
