# Wavefront shipping code layout isolation (buster#6039)

9700X (`benchpress`, AMD Ryzen 7 9700X, pinned to CPU 2) Step 1 isolation and IBS fetch attribution for [buster#6039](https://github.com/buster14a/buster/issues/6039), recorded at handoff before Step 3 multi-commit durability runs.

All binaries were compiled with CI's pinned Clang 23.1.4 (`znver5` host flags, `drivers.flags` for `main` / `#5836` flags for `4c4e16d6` and `ce0ce561`). Surgical single-section variants relink the exact unmodified `.o` object via GNU ld scripts with zero-byte drift on every untouched section (`addresses.txt`, `bins.sha256`). Every `perf stat` measurement runs fresh binary copies on `/dev/shm` each round with alternating arm order and 100.00% non-multiplexed hardware counters (`exp1a.tsv`, `exp1b_p1.tsv`, `exp1b_p2.tsv`).

## Tested revisions

- Historical `#6039` pair (2026-12-22): `4c4e16d6f2eae9173f8ee0d8ef0e8d0dc4e0d141` vs `ce0ce56184045c2c6268192bd2c85f95c623e904`
- Current `main` (2026-12-29): `b5a815d2` (merge base for handoff)

## 1. Archive check: 60 existing 8-pad `buster-cc` sweeps (42 unique `main` commits, Dec 27–29)

Across 42 unique `main` commits already archived in `buster-performance` (Dec 27–29), `p0` is near the 8-pad mean on average while `p1584` and `p2112` show a consistent dip on `sqlite3` and `shell`, and `p0` itself swings from `0.995` to `1.012` from commit to commit:

| Corpus (unique commits) | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `sqlite3` (42) | 1.0006 | 1.0015 | 1.0005 | **0.9984** | 0.9987 | 1.0004 | 0.9999 | 1.0000 |
| `shell` (42) | 1.0001 | 1.0006 | 1.0010 | **0.9983** | 0.9991 | 1.0013 | 1.0000 | 0.9998 |
| `lua33` (16) | **0.9977** | 1.0003 | 1.0024 | 0.9993 | 0.9992 | 0.9987 | 1.0013 | 1.0010 |
| `musl1336` (16) | 0.9995 | 0.9993 | 1.0017 | 0.9992 | 1.0011 | 0.9989 | 1.0005 | 0.9998 |

Repeated sweeps of the same commit reproduce their pad profile tightly (e.g. `02ab6632c2`, 5 sweeps: `p0` slow at `1.0022` on `sqlite3` and `1.0025` on `shell`, `p1584` best at `0.9971`/`0.9967`; `3ee23462c4`: `p0` fast at `0.9957`/`0.9967`).

## 2. Experiment 1A: historical `ce0ce561` vs `4c4e16d6` (Step 1 isolation)

Medians over 12 (`sqlite3`), 10 (`shell`), and 10 (`lua33`) fresh-copy rounds on the 9700X (`exp1a.tsv`; `musl1336` exited early in warm-up because `find` picked up non-x86_64 arch files, fixed in `exp1b_run.sh`). All ratios relative to `ce0c_p0`:

| Arm | `sqlite3` cycles | `sqlite3` `ic_miss` / `oc_miss` / `fe_noop` | `shell` cycles | `lua33` cycles | `lua33` `bmiss` |
| --- | ---: | --- | ---: | ---: | ---: |
| `4c4e_p0` (`insns` 0.9948) | 0.9889 | 0.954 / 0.962 / 0.975 | 0.9950 | 0.9960 | 0.9946 |
| `ce0c_p0` (shipping) | 1.0000 | 1.000 / 1.000 / 1.000 | 1.0000 | 1.0000 | 1.0000 |
| `ce0c_p528` (all +528) | **0.9938** | 0.961 / 0.950 / 0.977 | 0.9950 | **0.9932** | 0.9843 |
| `ce0c_wfe_match` (only `.text.wf_warm_fe` → `4c4e`) | 0.9969 | 0.972 / 0.985 / 0.996 | 0.9961 | 0.9941 | 0.9882 |
| `ce0c_wfe_528` (only `.text.wf_warm_fe` +528) | 0.9970 | 0.976 / 0.985 / 0.997 | 0.9973 | 0.9939 | 0.9893 |
| `ce0c_hot_528_only` (only `.text.wf_hot_*` +528) | **0.9949** | 1.006 / 0.957 / 0.986 | **0.9941** | 0.9950 | 0.9860 |
| `ce0c_hot_528_fe4k` (only `.text.wf_hot_*` +528, fe 4K) | 0.9951 | 0.991 / 0.970 / 0.983 | **0.9938** | 0.9942 | 0.9877 |
| `ce0c_hotbe_528` (only `.text.wf_hot_be` +528) | 0.9982 | 1.026 / 0.963 / 0.996 | 0.9940 | 0.9959 | 0.9897 |
| `ce0c_hotencfe_528` (only `.text.wf_hot_enc+fe` +528) | 0.9973 | 0.964 / 1.009 / 0.986 | 0.9966 | 0.9975 | 0.9935 |

At `ce0ce561`, both `.text.wf_warm_fe` and `.text.wf_hot_*` contributed independently: moving `.text.wf_warm_fe` alone saved `-0.30%` to `-0.31%` on `sqlite3` and `-0.59%` to `-0.61%` on `lua33`, while moving `.text.wf_hot_*` alone saved `-0.49%` to `-0.51%` on `sqlite3` and `-0.59%` to `-0.62%` on `shell`.

## 3. Experiment 1B: current `main` (`b5a815d2`, all four workloads)

Two short holds (`exp1b_p1.tsv` 23 s, `exp1b_p2.tsv` 26 s), 12/10/10/6 fresh-copy rounds across `sqlite3`, `shell`, `lua33`, and `musl1336` (exact 1,336 units). All `insns` ratios = `1.0000`, 100.00% non-multiplexed. Medians relative to `main_p0`:

### Part 1: standard pads and `.text.wf_warm_fe` isolation (`exp1b_p1.tsv`)

| Arm | `sqlite3` cycles | `sqlite3` `ic_miss` / `oc_miss` / `fe_noop` | `shell` cycles | `lua33` cycles | `musl1336` cycles |
| --- | ---: | --- | ---: | ---: | ---: |
| `main_p0` | 1.0000 | 1.000 / 1.000 / 1.000 | 1.0000 | 1.0000 | 1.0000 |
| `main_p528` | 0.9946 | 0.991 / 0.987 / 0.995 | 0.9980 | 0.9900 | 0.9973 |
| `main_p1584` | **0.9878** | **0.938 / 0.964 / 0.975** | **0.9953** | **0.9880** | 0.9987 |
| `main_p2112` | 0.9955 | 0.973 / 1.007 / 0.987 | 1.0012 | 0.9921 | 0.9959 |
| `main_wfe_4k` (only `.text.wf_warm_fe` ALIGN 4K) | 0.9973 | 1.008 / 1.002 / 0.995 | 1.0022 | 1.0028 | 1.0004 |
| `main_wfe_528` (only `.text.wf_warm_fe` +528) | 0.9985 | 1.000 / 1.008 / 0.999 | 1.0008 | 0.9909 | 0.9955 |
| `main_wfe_1584` (only `.text.wf_warm_fe` +1584) | 1.0001 | 1.005 / 1.013 / 1.005 | 0.9996 | 0.9971 | 0.9966 |

### Part 2: `.text.wf_hot_*` surgical isolation and section order (`exp1b_p2.tsv`)

| Arm | `sqlite3` cycles | `sqlite3` `ic_miss` / `oc_miss` / `fe_noop` | `shell` cycles | `lua33` cycles | `musl1336` cycles |
| --- | ---: | --- | ---: | ---: | ---: |
| `main_p0` | 1.0000 | 1.000 / 1.000 / 1.000 | 1.0000 | 1.0000 | 1.0000 |
| `main_hot_1584` (all `.text.wf_hot_*` +1584) | **0.9940** | **0.929 / 0.988 / 0.990** | 0.9979 | 0.9953 | 0.9980 |
| `main_hotbe_1584` (only `.text.wf_hot_be*` +1584) | **0.9944** | **0.942 / 0.984 / 0.988** | **0.9968** | **0.9963** | **0.9972** |
| `main_hotbe_2048` (only `.text.wf_hot_be*` +2048, `line=0x00`) | 0.9953 | 0.957 / 0.983 / 0.987 | **0.9967** | 0.9976 | 0.9996 |
| `main_hotenc_1584` (only `.text.wf_hot_enc` +1584) | 1.0019 | 1.002 / 1.000 / 0.999 | 1.0001 | 0.9986 | 1.0052 |
| `main_hotfe_4k` (only `.text.wf_hot_fe` ALIGN 4K) | 1.0028 | 0.991 / 1.003 / 0.998 | 0.9974 | 0.9986 | 1.0034 |
| `main_hotfe_1584` (only `.text.wf_hot_fe` +1584) | 1.0031 | 0.987 / 1.001 / 0.995 | 0.9997 | 1.0018 | 1.0012 |
| `main_hotfirst_p0` (`.text.wf_hot_*` before `.text`/warm) | 1.0017 | 0.988 / 0.990 / 0.994 | 0.9985 | 0.9942 | 0.9974 |

## 4. IBS fetch attribution on `main` (`sqlite3.c`, `ibs_summary.txt`, `ibs/*.tsv`)

`perf record -e ibs_fetch/swfilt=1/u -c 20000` over 20 consecutive compiles of `sqlite3.c` (~13.3–13.6 K samples per arm):

| Section | `main_p0` IC / OC | `main_hotbe_1584` IC / OC | `main_hotbe_2048` IC / OC | `main_p1584` IC / OC |
| --- | ---: | ---: | ---: | ---: |
| `.text.wf_warm_be` (20.0 KiB, `align=16`) | 163 / 522 | **126 / 457** | 172 / 508 | **143 / 454** |
| `.text.wf_hot_be_walk` (3.2 KiB) | 37 / 118 | **25 / 111** | **22 / 98** | **22 / 107** |
| `.text.wf_hot_be_head` (2.3 KiB) | 16 / 54 | **9 / 41** | 15 / 36 | **11 / 40** |
| `.text.wf_hot_be` (5.6 KiB) | 36 / 215 | 32 / 221 | 38 / 234 | 40 / 235 |
| `.text.wf_warm_fe` (301.5 KiB) | 296 / 688 | 296 / 717 | 303 / 706 | 295 / 703 |
| `.text.unlikely.` (771.6 KiB) | 265 / 590 | 266 / 568 | 272 / 562 | 244 / 573 |

Moving **only `.text.wf_hot_be*`** by `+1584` B cut `.text.wf_warm_be` IBS L1I misses from `163 -> 126` (`-23%`) and Op-Cache misses from `522 -> 457` (`-12.5%`), even though `.text.wf_warm_be` did not move a single byte (`wf_stmt_local_decl_impl_warm` IC `26 -> 17` / OC `90 -> 63`; `wf_parse_fast_type_warm` IC `16 -> 5` / OC `36 -> 18`; `wf_stmt_ctrl_warm` IC `17 -> 10`; `wf_lower_function_body_fast` IC `37 -> 25`).

Notice `.text.wf_warm_be` (`20.0 KiB`) currently has `sh_addralign = 16` (no function uses `BUSTER_WF_WARM_BE_HEAD` / `BUSTER_WF_PRESERVE_WARM_HEAD`), so every upstream size change in `.text.unlikely.`, `.text`, or `.text.wf_cold_tail` shifts `.text.wf_warm_be` to a different set offset relative to `.text.wf_hot_be*` (`0x000` mod 4096).

## Next steps (Step 2 & Step 3 of buster#6039)

1. Test fixed relative L1I-set placement between `.text.wf_hot_be*` and `.text.wf_warm_be` (e.g., page-aligning `.text.wf_warm_be` and testing fixed relative offsets `0, 512, 1024, 1536, 1584, 2048, 2560, 3072, 3584` between `.text.wf_hot_be*` and `.text.wf_warm_be`), and coordinate with PR #6949 (`#6775`, which puts `.text.wf_hot_*` before `.text` + `.text.wf_warm_*` in `src/buster/app/cc.ld`).
2. Run Step 3 durability checks across multiple unrelated commits (`02ab6632c2`, `3ee23462c4`, `b5a815d2`, and a fresh unrelated engine change) on all four workloads (`sqlite3`, `shell`, `lua33`, `musl1336`).
3. If a fixed alignment/offset holds across unrelated commits with no regression on any of the four workloads, implement it, run full `wf_gates` + review + `wf_bench --sweep`; otherwise close `#6039` per Step 3.
