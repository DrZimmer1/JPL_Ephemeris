# Release, licensing and limitations

Version 0.1.2 RC3 is a preliminary release. It includes the independent DAF/SPK reader and astronomical implementation, public tables, interfaces, examples and tests. BSP files and original `.eph` kernels are not included in the repository.

`LICENSE` is the MIT license, copyright 2026 DrZimmer. Proprietary, closed-source and commercial use is permitted without disclosing application source, provided the author/copyright and permission notices are retained in copies or substantial portions. Contact: DrZimmer@yandex.ru; https://t.me/DrZimmer. See `NOTICE.txt`. The IAU 2000B table comes from ERFA; its original license is preserved in `licenses/ERFA.txt`. Keep applicable notices when distributing full ERFA builds. Swiss Ephemeris is used only by an external validation script, is not linked into the engine and is not included in the binaries. Data licenses must be checked with their providers; this library does not override them.

## Limitations

- The high-level model is limited to the 1500–2700 TT guard window; raw states are available within BSP coverage. Reading historical kernels is not a promise of ancient-chart accuracy: long-term orientation and ΔT require separate models.
- Real DE431/DE441 and full DE442 require separate validation; interpolation of the Chiron BSP is not independent confirmation of its orbit.
- Interpolated Lilith is a distinct model; do not expect equivalence with SWE.
- The solar polytrope is approximate; Shapiro delay and multi-body deflection are not implemented.
- The parser is intended for verified files; untrusted inputs need application-side limits, corrupt-input tests and a separate security assessment.
- Do not commit private integration archives or multi-gigabyte kernels; publish links, checksums and reports. Do not accept arbitrary paths from HTTP clients; select allowed BSPs server-side.
- Android binaries statically link the NDK C++ runtime; notices are in `licenses/NDK_NOTICE` and `licenses/NDK_NOTICE.toolchain` and should be retained when redistributing.

Author profile: https://github.com/DrZimmer1. Repository: https://github.com/DrZimmer1/JPL_Ephemeris.
