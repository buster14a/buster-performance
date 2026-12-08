# Object writer `.rela.debug_info` order (#4353)

Receipts for buster14a/buster PR #4486, which emits `.rela.debug_info` in offset order from
`object_fill_debug`.

Commands (repository root of the PR checkout; base = `ed4b2de1c`, after = `740304890`):

- `build-both.sh`: Release builds of the base and after trees, each under `cores -n 2`.
- `check-order.sh`: `lapi.c -c -g` compiled by both compilers under `cores -n 1`, then `readelf -rW`, then `check-order.py`.
- `run-tests.sh`: `test-object-writer --cross-check`, `test-debug`, `test-foreign --cross-check`, each under `cores -n 1`.

Results:

| check | base | after |
|---|---|---|
| `.rela.debug_info` out-of-order steps (lapi.c, 503 entries) | 1 | 0 |
| `test-object-writer --cross-check` | - | 1503 checks, 0 failed (debug cross-check 192, 0 failed) |
| `test-debug` | - | pass |
| `test-foreign --cross-check` | - | 6506 checks, 0 failures |

Files: `lapi-order.txt` (order check), `lapi-base.readelf` and `lapi-after.readelf` (readelf output),
`*-build.log`, `lapi-*.log`, `*.log` for the three test suites.

Not included: the census counts (Lua base 23/95 fallback sections, after 0; sqlite3 base 2/6, after 0) from the
earlier census run. Their raw logs were in a scratch folder that was cleared, so they were not re-measured.
Timing was not measured.

Agent session: 04d7c688-62fd-4505-a621-fc2dc7d17322 (Claude Code session ID; no share URL is exposed).
Model: Anthropic / claude-haiku-5-5.
