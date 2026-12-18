# Security audits

**Rule (Kr3m, 2026-12-18):** every feature passes NOTQ3L's security audits before it is committed
(`tmp/NOTQ3L/claude-notes/security.md`: sanitizer build and memory sweep on Linux and Windows, fuzz targets for every
reader of outside input, clang's static analyzer against a baseline, round-trip tests, components and CVEs, SBOM,
reproducible builds).

## What gpl-defrag has today

| Audit | How | Status |
|---|---|---|
| Sanitizer build | `make -C engine SANITIZE=1 release` → `engine/build/sanitize/`; server and a headless client run under ASan, UBSan and LeakSanitizer | runs; scripted by hand per feature (to be made a `memsweep` target) |
| Static analysis | `clang --analyze -std=gnu17 -DCGAME <file>` on changed files | by hand; NOTQ3L's `tests/analyze/run.py` and a baseline still to port |
| Reproducible builds | `REPRO_CFLAGS` and `SOURCE_DATE_EPOCH` in `engine/Makefile` (merged from NOTQ3L) | flags in; no `test-repro` yet |
| Fuzzing, round trips, components/CVEs, SBOM | — | not ported yet |

Porting NOTQ3L's tooling (`tests/analyze`, `tests/memory`, `tests/fuzz`, `packaging/`, `scripts/vuln-check.py`) is the
step after the SuperHUD.

## Findings

- SuperHUD (2026-12-18): the analyzer's findings in the imported files are exactly NOTQ3L's baseline entries for them
  (stack text pointers used only inside the routine, `OSP_MEMORY_CHECK` not known to stop); gpl-defrag's own files have
  none. UBSan found `rand()`'s signed overflow in `bg_lib.c` (inherited); fixed as NOTQ3L did (unsigned seed).
