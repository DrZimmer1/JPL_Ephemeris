# Third-party notices

- NASA/JPL NAIF DAF/SPK documentation and externally obtained planetary kernels: https://naif.jpl.nasa.gov/ . Data are not bundled in the public source distribution. Check the applicable terms for redistribution of any particular kernel.
- IAU 2000B table derived from ERFA: see `licenses/ERFA.txt` (retain notice). Optional full ERFA build is a separate dependency; its license applies.
- Swiss Ephemeris/pyswisseph, NumPy and SciPy are QA-only; no SWE source or linked runtime is included in the standard library. See `requirements-qa.txt` for the test environment.
- This independent project is not an official NASA/JPL product. The project is distributed under MIT, copyright 2026 DrZimmer; third-party notices remain applicable.
- Android NDK r27 builds use a statically linked C++ runtime. The NDK/LLVM/libc++ runtime notices are retained under `licenses/NDK_NOTICE` and `licenses/NDK_NOTICE.toolchain`; keep them when redistributing the Android binaries.
- The separate Linux x86-64 ERFA profile links dynamically to system `liberfa.so.1` (Debian `liberfa1` 2.0.1-1+b2). The system library is not bundled; see `results/linux/erfa/debian_copyright.txt`.
