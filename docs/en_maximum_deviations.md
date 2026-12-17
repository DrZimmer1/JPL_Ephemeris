# Maximum deviations

## Scale

1° = 60′ = 3600″; 1′ = 60″; 1″ = 0.0166667′ = 0.000277778°. One milliarcsecond (1 mas) = 0.000000277778°. Ordinary planetary differences are a few thousandths of an arcsecond.

Same DE440 (BSP and original `.eph`), SWE 2.10.03 with JPLEPH verified, 2,133 dates, 31,995 results across 15 objects. These are sampled maxima, not guaranteed bounds or absolute physical accuracy.

```text
+---------+------------+-------------+----------------+
| Object  | arcsec (″) | arcmin (′)  | deg (°)        |
+---------+------------+-------------+----------------+
| Sun     | 0.001802   | 0.000030040 | 0.000000500672 |
| Moon    | 0.003192   | 0.000053208 | 0.000000886803 |
| Mercury | 0.001813   | 0.000030218 | 0.000000503641 |
| Venus   | 0.001796   | 0.000029934 | 0.000000498894 |
| Mars    | 0.001748   | 0.000029129 | 0.000000485491 |
| Jupiter | 0.001766   | 0.000029428 | 0.000000490473 |
| Saturn  | 0.001776   | 0.000029605 | 0.000000493425 |
| Uranus  | 0.001779   | 0.000029657 | 0.000000494291 |
| Neptune | 0.001764   | 0.000029398 | 0.000000489964 |
| Pluto   | 0.001559   | 0.000025982 | 0.000000433034 |
+---------+------------+-------------+----------------+
```

Standard-profile maximum: 0.00319249″ (Moon), about 313 times smaller than 1″, 18,794 times smaller than 1′ and 1.13 million times smaller than 1°. Full ERFA: 0.00412929″. A 5° orb is 18,000″; 0.1° is 360″.

## Display example

Illustrative pair, not a measured pair: SWE 123.4567890° and JPL 123.4567895° differ by 0.0018″.

```text
+-------------------+-----------------+-----------------+
| Format            | SWE             | JPL             |
+-------------------+-----------------+-----------------+
| Degrees           | 123.4567890°    | 123.4567895°    |
| Degrees / minutes | 123°27.40734′   | 123°27.40737′   |
| DMS               | 123°27′24.4404″ | 123°27′24.4422″ |
| Rounded DMS       | 123°27′24″      | 123°27′24″      |
+-------------------+-----------------+-----------------+
```

The last displayed digit can differ exactly at a rounding boundary.

## Practical tasks

```text
+----------------------------------+------------------------------------------------+
| Task                             | Effect                                         |
+----------------------------------+------------------------------------------------+
| Natal charts, synastry, transits | Usually imperceptible for planetary positions  |
| Aspects and patterns             | Check exact orb boundaries                     |
| Ingresses, elections             | Depends on relative speed and threshold        |
| Solar/lunar returns              | Account for both longitudes and time scale     |
| Stations                         | Separate acceleration and nutation sensitivity |
| Historical charts                | Separate time scale, orientation and houses    |
| Interpolated Lilith              | Different model; events may differ             |
+----------------------------------+------------------------------------------------+
```

## Event timing

With nonzero relative speed v (degrees/day), |Δt| ≈ 24 |Δλ″ / v| seconds of time. Sun: 0.0018024″ at 1°/day ≈ 0.0433 s. Moon: 0.0031925″ at 13°/day ≈ 0.0059 s. Pluto: 0.0015589″ at 0.02°/day ≈ 1.87 s. Aspects involve both objects; solar returns involve natal and transit Sun. Near stations this formula is invalid; Δt ≈ −Δv/a. On 71 stations in 2024–2027 with identical differentiation: 2000B vs SWE max 0.164 s, ERFA vs SWE 27.599 s, no nutation 0.207 s. These are not comparisons with native SWE speed or absolute timing guarantees.

## Larger deviations

```text
+------------------------------------+-------------+--------------+----------------+
| Case                               | arcsec (″)  | arcmin (′)   | deg (°)        |
+------------------------------------+-------------+--------------+----------------+
| Planets 2000B                      | 0.003192    | 0.000053208  | 0.000000886803 |
| Planets ERFA                       | 0.004129    | 0.000068821  | 0.000001147025 |
| Solar occultations (both profiles) | 0.313888    | 0.005231465  | 0.000087191088 |
| Mean node                          | 0.324029    | 0.005400475  | 0.000090007921 |
| True node                          | 0.021236    | 0.000353926  | 0.000005898760 |
| Mean Lilith                        | 0.355296    | 0.005921607  | 0.000098693443 |
| True Lilith                        | 0.525640    | 0.008760669  | 0.000146011154 |
| Interpolated Lilith                | 1660.855626 | 27.680927106 | 0.461348785095 |
+------------------------------------+-------------+--------------+----------------+
```

Lunar point rows use the standard profile; south nodes oppose north nodes by definition. Interpolated Lilith has 38 speed-sign mismatches with SWE in 2,133 dates; this is a distinct model, not a drop-in equivalent. Solar occultations use a dense 1,154-sample test per profile; a body behind the Sun is not optically visible. Chiron uses a separate BSP: 7,272 anchor-state checks validate reading, not an independent orbit. High-level calculations are guarded to 1500–2700 TT; historical accuracy is not established.

Conclusion: ordinary planetary calculations agree closely with SWE; rare boundary events, Lilith model selection and historical tasks deserve separate care. This evaluates computation, not the validity of astrological interpretations.

Numerical sources: [standard SWE](../results/current/swe_summary.json), [ERFA SWE](../results/linux/erfa/swe_summary.json), [solar](../results/current/solar_summary.json), [ERFA solar](../results/linux/erfa/solar_summary.json), [stations](../results/current/station_summary.json), [ERFA stations](../results/linux/erfa/station_summary.json).
