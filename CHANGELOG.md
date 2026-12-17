# Changelog

## 0.1.2 RC3 — 2026-12-16

- Native full and selected calculation / JSON methods in C++, C ABI, CPython and PHP.
- Five additive C ABI exports; ABI version 1 retained.
- Strict ordered selection of 1–18 names with atomic failure; no unused Chiron requirement for selected requests.
- Supported-name catalog, runnable examples, unified source manifest and updated documentation.
- Prebuilt Windows, Linux and Android binaries and PHP implementation.

## 0.1.1 RC2

- Python and PHP batch API: `calculate_all()` and `calculate_all_json()`.
- Refactored names, comments and calculation blocks without changing numerical results.
- Strict calculation flags and supported derivative steps; explicit apparent-model date window.
- C++ contexts take a snapshot of the kernel catalog; C ABI updates it transactionally.
- C ABI revision 1, named result codes, C consumer test, Windows x86/x64 CI matrix.
- Automated numerical regression thresholds and portable reference vectors.
- Linux x86-64, i686 and ARM64 builds; optional full ERFA profile; Android API-24 build for four ABIs.
- Complete runnable examples for Python, PHP, C and C++.

## 0.1.0 RC

Initial standalone implementation of DAF/SPK and apparent coordinates, C ABI, CPython and PHP ports, reference comparisons and reproducible tests.
