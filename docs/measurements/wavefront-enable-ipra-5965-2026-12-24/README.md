# Per-driver `-mllvm -enable-ipra` timing (buster#5965), 2026-12-24

Per-driver measurement of `-mllvm -enable-ipra` on the Ryzen 7 9700X (`benchpress`), requested in
[buster#5965](https://github.com/buster14a/buster/issues/5965). Base tree: buster `main`
`c43eb09bade2e176e68d09a71d6a8bf85e3bc876`, pinned Clang 23.1.4 (`7a941dfb`), Zen 5 host flags
(`BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags`), cold processes pinned to CPU 2, balanced
four-arm order (`noipra`, `ipra`, `ipra-again`, `noipra-again`, `--copies 2` = 4 fresh copies per
build, eliminating round-order bias and providing an A/A control per cell), under per-hold 9700X
locks (`<= 115 s` each).

Ratios below are `ipra / noipra` (with `-mllvm -enable-ipra` divided by without it); below `1.000`
means `-enable-ipra` is faster, above `1.000` means `-enable-ipra` is slower. Decision rule from
#5965 / #5819: keep the flag where no corpus is over `1.002` in the mean of its placements, and
take it off a driver that gains nothing.

## `buster-wf-opt --wf-opt -O2`: **DROP `-mllvm -enable-ipra`** (no gain, Lua `1.0029`, musl slower at every pad)

25 rounds after warm-up round 0, balanced 4-arm (`--copies 2`, 4 fresh copies/build), placements
`0`, `528`, and `1040` (`opt-summary.txt`, `raw-opt/`):

- **Placement check note:** `wf_bench --check-placements` caught a collision on `wf_opt_ssa_finalize`
  in `bin-ipra/buster-wf-opt` between `p0` (`0x587090`) and `p48` (`0x586090`, both `addr & 0xfff == 0x090`;
  `logs/build.log`). Replacing `p48` with `p528` passed `--check-placements` for all 8 checked
  symbols on both arms (`logs/opt_extra_pads.log`).

| corpus | `p0` | `p528` | `p1040` | mean (`ipra/noipra`) | mean (`noipra/ipra`) |
| --- | ---: | ---: | ---: | ---: | ---: |
| `sqlite` | 1.0019 | 0.9995 | 0.9973 | **0.9996** | 1.0004 |
| `shell` | 1.0029 | 1.0020 | 0.9929 | **0.9992** | 1.0008 |
| `lua` | 1.0060 | 1.0031 | 0.9995 | **1.0029** | 0.9971 |
| `musl` | 1.0014 | 1.0018 | 1.0027 | **1.0019** | 0.9981 |
| **mean (12 cells)** | | | | **1.0009** | **0.9991** |

Hardware counters at shipping placement `p0` (9 interleaved rounds, `perf stat`, `counters.txt`):

| corpus | `instructions:u` (`ipra/noipra`) | `cycles:u` (`ipra/noipra`) | `branch-misses:u` (`ipra/noipra`) |
| --- | ---: | ---: | ---: |
| `sqlite` | 0.9949 | **1.0026** | 1.0049 |
| `shell` | 0.9951 | **1.0012** | 1.0043 |
| `lua` | 0.9936 | **1.0037** | 1.0064 |
| `musl` | 0.9947 | **1.0113** | 1.0054 |

`-enable-ipra` trims ~0.5% of user instructions on `buster-wf-opt`, yet increases both user cycles
(`+0.12%` to `+1.13%`) and user branch misses (`+0.43%` to `+0.64%`) on all four corpora. Lua's
3-placement mean (`1.0029`) exceeds the `1.002` gate, musl is slower at all three placements
(`1.0014`, `1.0018`, `1.0027`), and overall 12-cell mean is `1.0009`. **Decision: remove
`-mllvm -enable-ipra` from `buster-wf-opt`.**

## `buster-wf-cc`: **KEEP `-mllvm -enable-ipra`** (0.43% faster, every corpus < 1.000)

13 rounds after warm-up round 0, balanced 4-arm (`--copies 2`, 4 fresh copies/build), placements
`0`, `48`, and `1040` (all 7 checked symbols distinct on both arms; `cc-summary.txt`, `raw-cc/`):

| corpus | `p0` | `p48` | `p1040` | mean (`ipra/noipra`) |
| --- | ---: | ---: | ---: | ---: |
| `sqlite` | 0.9935 | 0.9924 | 0.9991 | **0.9950** |
| `shell` | 0.9969 | 0.9965 | 0.9938 | **0.9958** |
| `lua` | 0.9955 | 0.9954 | 0.9945 | **0.9951** |
| `raddbg` | 0.9962 | 0.9890 | 0.9964 | **0.9939** |
| `radbin` | 1.0001 | 0.9978 | 0.9979 | **0.9986** |
| `lnk` | 0.9990 | 0.9937 | 0.9961 | **0.9962** |
| `musl` | 0.9957 | 0.9937 | 0.9965 | **0.9953** |
| **mean (21 cells)** | | | | **0.9957** |

Hardware counters at shipping placement `p0` (9 interleaved rounds, `perf stat`, `counters.txt`):

| corpus | `instructions:u` (`ipra/noipra`) | `cycles:u` (`ipra/noipra`) | `branch-misses:u` (`ipra/noipra`) |
| --- | ---: | ---: | ---: |
| `sqlite` | 0.9957 | **0.9982** | 1.0010 |
| `shell` | 0.9957 | **0.9963** | 0.9988 |
| `lua` | 0.9967 | **0.9913** | 1.0006 |
| `raddbg` | 0.9958 | **0.9968** | 1.0048 |
| `radbin` | 0.9947 | **0.9990** | 1.0038 |
| `lnk` | 0.9948 | **0.9975** | 1.0058 |
| `musl` | 0.9992 | **0.9911** | 1.0035 |

Every single one of the 7 corpora is faster with `-enable-ipra` in both wall-clock mean
(`0.9939` to `0.9986`, 21-cell mean `0.9957`, `-0.43%`) and shipping-placement user cycles
(`0.9911` to `0.9990`). **Decision: keep `-mllvm -enable-ipra` on `buster-wf-cc` (and `buster-wf`,
`buster-wf-cxx` in `tools/wavefront/drivers.flags`).**

## Object identity

- `logs/objid-cc.log`: `buster-wf-cc` produces byte-identical objects between `noipra` and `ipra`
  on all 7 corpora (1,374 objects, exit 0).
- `logs/objid-wf.log`: `buster-wf` produces byte-identical objects on all 7 corpora (1,374 objects,
  exit 0).
- `logs/optid.log`: `buster-wf-opt --wf-opt -O2` (one process per unit) accepts all 1,374 units
  across all 7 corpora (`sqlite`: 1, `shell`: 1, `raddbg`: 1, `radbin`: 1, `lnk`: 1, `lua`: 33,
  `musl`: 1,336) with identical exit status 0, messages, and byte-identical objects between `noipra`
  and `ipra`.

## Current-base 8-pad shipping sweep (`000cd91` vs `93b02fb`)

Following PR #6331 review feedback (`wf_bench --sweep` switched to strict per-revision
`wf_driver_flags_resolve`), qualified the actual shipping pair on current `main` (`000cd91`,
resolved via the `#5964..#5965` legacy fallback with `-mllvm -enable-ipra`) against PR head
`93b02fb` (resolved via `tools/wavefront/drivers.flags` without `-mllvm -enable-ipra`) across all
eight standard placements (`0..3696`, 25 rounds, balanced 4-arm, 4 fresh copies/build,
`BUSTER_SWEEP_DRIVER=buster-wf-opt`, `BUSTER_SWEEP_CORPORA=sqlite3,shell,lua33`;
`sweep-000cd91-93b02fb/`):

| corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | mean (`head/main`) | mean (`ipra/noipra`) | max |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` | 0.9971 | 0.9986 | 0.9965 | 0.9954 | 0.9909 | 0.9966 | 0.9991 | 1.0041 | **0.9973** | **1.0028** | 1.0041 |
| `shell` | 0.9980 | 0.9979 | 0.9967 | 0.9960 | 0.9928 | 0.9944 | 0.9986 | 1.0030 | **0.9972** | **1.0028** | 1.0030 |
| `lua33` | 0.9976 | 1.0019 | 0.9976 | 0.9968 | 1.0000 | 1.0022 | 0.9992 | 1.0035 | **0.9998** | **1.0002** | 1.0035 |

- **24-cell mean (`head/main` = `noipra/ipra`): `0.9981`** (`-0.19%` faster without `-enable-ipra`).
- **Slowest placement: `1.0041`** (`sqlite3` at `p3696`) — cleanly within the 1% gate (`<= 1.0100`),
  zero retests needed. Both `sqlite3` and `shell` are faster on 7/8 placements (`0.9973` and
  `0.9972` mean; `ipra/noipra = 1.0028` > `1.002`).

## Files

- `opt-summary.txt`, `cc-summary.txt`, `counters.txt`: parsed wall-clock tables and `perf stat` medians (`c43eb09b`).
- `raw-opt/`, `raw-cc/`: complete `wf_bench --pair --copies 2` raw sample logs for all 33 cells (`c43eb09b`).
- `logs/`: `build-flags.txt`, `build.log`, `opt_extra_pads.log`, `stage_inputs.log`, `objid-*.log`,
  `optid.log`, and every per-hold log (with `/proc/loadavg` and top processes before/after each hold).
- `queue2.log`, `scripts/`: exact measurement harness run on `benchpress` (`c43eb09b`).
- `sweep-000cd91-93b02fb/`: current-base 8-pad `wf_bench --sweep` (`manifest`, `setup.log`, `run.log`, `sweep-table.md`, and all 24 verified `raw/p*-*.raw` files with receipts).
