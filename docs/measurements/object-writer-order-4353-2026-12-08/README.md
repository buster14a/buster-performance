# Object writer `.rela.debug_info` order (#4353)

Receipts for buster14a/buster PR #4486, which emits `.rela.debug_info` in offset order from
`object_fill_debug`.

Commands (base = `ed4b2de1c`, after = `740304890`):

- `build-both.sh`: Release builds of the base and after trees, each under `cores -n 2`.
- `check-order.sh`: `lapi.c -c -g` compiled by both compilers under `cores -n 1`, then `readelf -rW`, then `check-order.py`.
- `run-tests.sh`: `test-object-writer --cross-check`, `test-debug`, `test-foreign --cross-check`, each under `cores -n 1`.
- `census-remeasure.sh`: the census builds (`census-3453.patch` applied to each tree, plus one counter line in
  `foreign_debug.c` for the section-level fallback, counter 40 = fallback, 41 = common), then the Lua and sqlite3
  static `-g` links under `cores -n 1` with `BUSTER_IMPORT_CENSUS` set. `section-fallback.py` reads the counters.

Order check and tests:

| check | base | after |
|---|---|---|
| `.rela.debug_info` out-of-order steps (lapi.c, 503 entries) | 1 | 0 |
| `test-object-writer --cross-check` | - | 1503 checks, 0 failed (debug cross-check 192, 0 failed) |
| `test-debug` | - | pass |
| `test-foreign --cross-check` | - | 6506 checks, 0 failures |

Census (static `-g` links; `*.bin` are the 512-byte counter files):

| link | base: sections on the fallback | after: sections on the fallback |
|---|---:|---:|
| Lua 5.4.8 | 23 of 95 | 0 of 95 |
| sqlite3 shell | 2 of 6 | 0 of 6 |

Debug-relocation batches by vector: 1,031 (7,966 relocations) for Lua and 3,410 (27,249) for sqlite3, the same on both
trees; one at a time: 0 on both. The census patch applied in part to these commits (its debug-batch and fallback
counters applied; its archive and library counters did not, and are not reported).

Files: `lapi-order.txt` and `check-order.py` (order check), `lapi-base.readelf` and `lapi-after.readelf` (readelf
output), `*-build.log`, `lapi-*.log`, `*.log` for the test suites, `census-*` logs and `*.bin` counters.

Timing was not measured.

Agent session: 04d7c688-62fd-4505-a621-fc2dc7d17322 (Claude Code session ID; no share URL is exposed).
Model: Anthropic / claude-haiku-5-5.
