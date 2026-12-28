# Wavefront Opt: Lazy LSD Radix Sort of Global Symbol Spans (`buster#6594`, PR `#6671`)

Measurement record for [buster#6594](https://github.com/buster14a/buster/issues/6594) and [PR #6671](https://github.com/buster14a/buster/pull/6671).

## Revisions and symmetric `p3168` placement shim

- **Intended PR base (`origin/main`):** `1c4e6c05de1031a2c9f0b822fff075fa416a6d90` (tree `3db1edd385ffb36ab708ee0e2db9ad3453b1a14d`)
- **Intended PR head (`agy/6594-global-span-sort`):** `cf4d2db7bd01b088c1d5ed7a559fe89a44d5780b` (tree `cdb65e1a1049af1ee18d8b87fe71c4684d393650`)
- **`buster-cc` parity (`same-code`):** bit-for-bit identical between `1c4e6c05d` and `cf4d2db7bd01` (`1bb053ee14753483`, 2,801 functions, 0 moved), so no `buster-cc` sweep is needed.
- **Measured `buster-opt` sweep arms (symmetric local-only `p3168` shim):**
  - On `1c4e6c05d`, `wf_opt_ssa_finalize` collided in `addr & 0xfff == 0xdc0` between `p0` (`0x5e5dc0`) and `p3168` (`0x5e9dc0`).
  - Following the `#6473` precedent, `opt/pad.patch` adds 64 bytes of `0xcc` padding to `.text.wf_opt_ssa` strictly under `#if (BUSTER_WF_HOT_PAD_BYTES) == 3168` in `src/buster/compiler/engine.h`, applied identically to both sweep arms and omitted from the PR branch:
    - Measured base (`sweep-6594-base`): `dddb3cbabedcad090e66188fa8e07739887c0b3a` (tree `f0b001cafa298b86bd1a966a11fa99ac1cd6af24`)
    - Measured head (`sweep-6594-head`): `44133057f302f72396c3c6f44ad18060932e5eb6` (tree `40c02a4b013a9c83678b70c1b968d3f593475c1b`)
  - Pads `p0`, `p528`, `p1056`, `p1584`, `p2112`, `p2640`, and `p3696` have zero shim bytes; `p3168` shifts `.text.wf_opt_ssa` by 64 bytes identically in both arms. All 8/8 hot symbols have 8 distinct `addr & 0xfff` offsets across all 8 pads on both arms (`check-placements: PASS`).

## 1. Operation counts (Cloud Xeon 8581C, source-coverage counters)

Measured per fresh process (`origin/main` `1c4e6c05d` vs `HEAD` `cf4d2db7bd01`); every profiling object matched its Release Clang 23.1.4 object byte for byte.

| Workload | Base shifts (`b1.c` insertion loops) | Head sort calls | Head radix hist / scatter moves | Reduction |
|---|---:|---:|---:|---:|
| `.bss` 1,024 rev (unqueried `.bss`) | 523,776 | 0 | 0 / 0 | eliminated |
| `.bss` 4,096 rev (unqueried `.bss`) | 8,386,560 | 0 | 0 / 0 | eliminated |
| `.bss` 8,192 rev (unqueried `.bss`) | 33,550,336 | 0 | 0 / 0 | eliminated |
| `.bss` 16,384 rev (unqueried `.bss`) | 134,209,536 | 0 | 0 / 0 | eliminated |
| `.data` 1,024 rev (queried `.data`) | 524,800 | 1 | 1,025 / 2,050 | 256x |
| `.data` 4,096 rev (queried `.data`) | 8,390,656 | 1 | 4,097 / 12,291 | 683x |
| `.data` 8,192 rev (queried `.data`) | 33,558,528 | 1 | 8,193 / 24,579 | 1,365x |
| `.data` 16,384 rev (queried `.data`) | 134,225,920 | 1 | 16,385 / 49,155 | 2,731x |
| `.tdata` 4,096 rev ref-only (unqueried) | 8,386,560 | 0 | 0 / 0 | eliminated |
| `.tdata` 4,096 rev with relocs (queried) | 8,386,560 | 1 | 4,096 / 8,192 | 1,024x |
| `raddbg_main.c` (828 `.data` spans) | 31,122 (+8 `.bss`) | 1 | 828 / 2,484 | 12.5x |
| `radbin_main.c` (254 `.data` spans) | 641 (+7 `.bss`) | 1 | 254 / 508 | 1.26x |
| `sqlite3.c` (97 `.data` spans) | 183 | 1 | 97 / 194 | 0.94x |

## 2. Byte-identical objects (`buster-opt` Release Clang 23.1.4)

1,612/1,612 objects compared byte-identical between `1c4e6c05d` and `cf4d2db7bd01`:
- musl: 1,337/1,337
- c-testsuite: 220/220
- Lua: 34/34
- SQLite: `sqlite3.c`, `shell.c`
- RAD Debugger: `raddbg_main.c`, `radbin_main.c`
- Synthetic `.bss`/`.data`/`.tdata`/static-local forward+reverse suites: 17/17

## 3. Ryzen 7 9700X qualification (`wf_bench --sweep`, `buster-opt -O2`)

Full receipts in `opt/report.md`, `opt/manifest`, `opt/machine`, `opt/run.log`, `opt/pad.patch`, and `opt/raw/*.raw`.

`buster-opt -O2`, head `44133057f` over its base `dddb3cbab` on the AMD Ryzen 7 9700X 8-Core Processor (`wf_bench --sweep`, `5ed8f67c12404121`): after-itself medians in the order main, head, head, main, 4 fresh copies a build, 25 rounds unless marked. Short runs bound the full ratio below 1.0075 and within 0.50 percentage points of the estimate. Controls and spreads use the observed rounds only.

| corpus | p0 | p528 | p1056 | p1584 | p2112 | p2640 | p3168 | p3696 | mean | slowest | main again | main copies' spread |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| sqlite3 | 1.0047 (15 rounds) | 1.0005 (17 rounds) | 0.9984 (15 rounds) | 1.0014 (15 rounds) | 0.9960 (15 rounds) | 1.0022 (15 rounds) | 1.0020 (17 rounds) | 0.9983 (17 rounds) | **1.0005** | 1.0047 | 0.9990 | 0.68% |
| shell | 1.0049 (19 rounds) | 1.0016 (21 rounds) | 1.0025 (15 rounds) | 1.0016 (17 rounds) | 0.9984 (17 rounds) | 1.0058 (19 rounds) | 1.0039 (17 rounds) | 0.9974 (19 rounds) | **1.0020** | 1.0058 | 1.0009 | 0.91% |
| raddbg | 1.0003 (19 rounds) | 0.9990 (15 rounds) | 1.0018 (15 rounds) | 1.0026 (15 rounds) | 0.9986 (15 rounds) | 1.0006 (17 rounds) | 1.0009 (15 rounds) | 1.0017 (15 rounds) | **1.0007** | 1.0026 | 1.0006 | 0.47% |
| radbin | 1.0017 (21 rounds) | 1.0001 (15 rounds) | 1.0037 (17 rounds) | 1.0045 (17 rounds) | 1.0020 (21 rounds) | 1.0005 (19 rounds) | 0.9987 (21 rounds) | 1.0045 (15 rounds) | **1.0020** | 1.0045 | 1.0006 | 0.84% |

**Verdict:** Within the 1% gate (32/32 cells, 0 retests; slowest placement `1.0058`, all means `1.0005`–`1.0020`).
