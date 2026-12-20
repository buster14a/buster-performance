# Wavefront `#5488` (`0C`): Buffer `wf_emit_raw_reloc_cold` (TLS) without flushing `mops[]`

- **Date:** 2026-12-20
- **Issue:** [buster14a/buster#5488](https://github.com/buster14a/buster/issues/5488) (Part of `#4961`, `#5219`, `#5297`)
- **Base commit:** `4e1cbec4452886aa92efd43b29e5da067570b9d2` (`origin/main`)
- **Candidate commit:** `2cea7ce78977495f7a14da31d3126d5ca22d6c2f` (`antigravity/wavefront-5488-raw-reloc-buffer`)
- **Host:** `benchpress` — AMD Ryzen 7 9700X (8-core Zen 5), Linux `6.18.50-2-lts`, CPU 2 pinned (`taskset -c 2`), SMT sibling CPU 10 offline, Clang 23.1.4 `-O3 -march=znver5`, under `~/buster-fast-bench/exclusive.sh`.

## Design Summary

- Keep `wf_encode_flush` (`.text.wf_hot_enc`) and all hot/warm sections **100% untouched (`+0 B`)**.
- Store `uint16_t raw_reloc_count` inside existing 4-byte struct padding before `fail_reason`, and keep `WfRawReloc raw_relocs[512]` plus `tls_relocs` metadata at the tail of `WfEngine` (zero field-offset shift, zero page faults on non-TLS units).
- In `wf_emit_raw_reloc_cold`, emit a zero-byte `WF_MOP_LABEL` + inline 4-byte `BUSTER_WF_MOP_FLAG_RAW` chunks without flushing `mops[]` (eliminating `raddbg_main.c`'s 2,261 mid-body TLS flushes).
- Drain `eng->raw_relocs[]` in `wf_flush_and_patch_tile` into demand-paged 4 KiB slab slice `eng->tls_relocs[]` (no backwards merge shifts, no 16 MiB `grow_slab` THP fault), and append once via `memcpy` right after `wf_fold_local_text_relocs` in `wf_build_elf`.

## Section Size Delta (`wf_cc.o`, `-O3 -march=znver5`)

| Section | Base (B) | Head (B) | Delta (B) |
|---|---:|---:|---:|
| `.text.wf_hot_fe` | `20,505` | `20,505` | **`+0`** |
| `.text.wf_hot_be` | `10,575` | `10,575` | **`+0`** |
| `.text.wf_hot_enc` | `3,509` | `3,509` | **`+0`** |
| `.text.wf_warm_fe` | `243,205` | `243,205` | **`+0`** |
| `.text.wf_warm_be` | `17,899` | `17,899` | **`+0`** |
| `.text` | `82,587` | `82,587` | **`+0`** |
| `.text.unlikely.` | `428,538` | `429,494` | `+956` |

## Object Parity & `#5302` Prologue-Trim Code-Size Wins

- `sqlite3.o`: **IDENTICAL** (`cmp`)
- `shell.o`: **IDENTICAL** (`cmp`)
- `lua` (32/32 units): **IDENTICAL** (`diff -rq`)
- `raddbg.o` `.text`: `4,211,480 -> 4,206,805 B` (**`-4,675 B`**; `.rela.text` `831,000 -> 831,000 B`, `+0 B`; 210 functions strictly smaller, 0 larger via unlocked `#5302` prologue trimming)
- `radbin.o` `.text`: `862,394 -> 862,286 B` (**`-108 B`**; `.rela.text` `+0 B`)
- `lnk.o` `.text`: `1,345,788 -> 1,345,728 B` (**`-60 B`**; `.rela.text` `+0 B`)

## Cold `wf_bench --pair` (3 Placements `0 / 1040 / 2096 B`, `--reps 25 --repeat 2`, CPU 2)

### `raddbg_main.c` (primary TLS target — wins 3/3 placements)

| Placement | Base after-itself (ms) | Head after-itself (ms) | Ratio (after-itself) | Ratio (after-other) |
|---|---:|---:|---:|---:|
| `pad=0` | `31.113` (`q1 31.100, q3 31.159`) | `31.098` (`q1 31.063, q3 31.135`) | **`0.9995x`** | `1.0001x` |
| `pad=1040` | `31.132` (`q1 31.105, q3 31.156`) | `31.076` (`q1 31.046, q3 31.103`) | **`0.9982x`** | `1.0000x` |
| `pad=2096` | `31.048` (`q1 31.027, q3 31.062`) | `31.003` (`q1 30.986, q3 31.023`) | **`0.9985x`** | `0.9992x` |
| **3-placement median** | **`31.113`** | **`31.076`** | **`0.9985x`** | **`1.0000x`** |

### `sqlite3.c` (non-TLS control — neutral, bit-identical `.o`)

| Placement | Base after-itself (ms) | Head after-itself (ms) | Ratio (after-itself) | Ratio (after-other) |
|---|---:|---:|---:|---:|
| `pad=0` | `8.625` | `8.626` | `1.0000x` | `0.9998x` |
| `pad=1040` | `8.627` | `8.653` | `1.0030x` | `1.0039x` |
| `pad=2096` | `8.632` | `8.614` | `0.9979x` | `0.9970x` |
| **3-placement median** | **`8.627`** | **`8.626`** | **`1.0000x`** | **`0.9998x`** |

## Hardware Counters on `raddbg_main.c` (`perf stat -j -r 9`, `100.0%` running share)

| Counter | `pad=0` delta | `pad=1040` delta | `pad=2096` delta | 3-placement median delta |
|---|---:|---:|---:|---:|
| `cycles:u` | `-713,555` (`-0.48%`) | `-509,457` (`-0.34%`) | `-791,198` (`-0.53%`) | **`-713,555` (`-0.48%`)** |
| `instructions:u` | `-345,650` (`-0.07%`) | `-345,648` (`-0.07%`) | `-345,649` (`-0.07%`) | **`-345,649` (`-0.07%`)** |
| `branches:u` | `-12,347` (`-0.02%`) | `-12,345` (`-0.02%`) | `-12,346` (`-0.02%`) | **`-12,346` (`-0.02%`)** |
| `branch-misses:u` | `-3,076` (`-0.25%`) | `-3,478` (`-0.28%`) | `-5,948` (`-0.48%`) | **`-3,478` (`-0.28%`)** |
| `cycles:k` | `+447,735` | `+85,290` | `+67,772` | `+85,290` |
| `op_cache_miss:u` | `-15,489` | `-261,468` | `+152,338` | `-15,489` |

## Artifacts

- `sections.txt`: `wf_cc.o` `.text*` section size diff
- `benchpress_parity_check.txt`: `.o` parity, `.text`/`.rela.text` sizes, host kernel/CPU info
- `nm/{base,head}_p{0,1040,2096}.nm`: hot-symbol addresses across all 3 placements
- `raw/pair_{raddbg,sqlite3}_p{0,1040,2096}.{raw,txt}`: full `wf_bench --pair` receipts
- `perf/raddbg_{base,head}_p{0,1040,2096}_e{1,2}.json`: raw `perf stat -j` receipts (`100.0%` running share)
