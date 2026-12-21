# Wavefront #5723: collapse cost and uncollapsed control for the 2 MiB text candidate

Decision: **NO-GO** for the 2 MiB text layout measured in [buster#5723](https://github.com/buster14a/buster/issues/5723).
No production build, source or segment protection is changed. This record answers the issue's unmeasured collapse-cost
and uncollapsed-control slice across all ten corpora, with four independent file copies per arm.

- Host: `benchpress` (AMD Ryzen 7 9700X, CPU 2 pinned, sibling CPU 10 offline, Linux `6.18.50-2-lts`,
  `CONFIG_READ_ONLY_THP_FOR_FS=y`, THP `[always]`, defrag `[madvise]`).
- Source: `buster` `6929515dc457669039e04b570f79136a865a4154` (`main`), built with the 9700X staged Clang 23.1.4
  and the production `buster-wf-cc` compile/link flags (`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror
  -mllvm -enable-ipra -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start`).
- All builds, runs and perf commands ran under per-command `exclusive.sh` holds. `provenance.txt`, `binaries.sha256`,
  `arm_copies.sha256` and the raw CSVs/scripts are in this directory.

## Arms

| arm | layout | expected huge mapping |
|---|---|---|
| `stck` | stock production `buster-wf-cc` | none (separate R / RX / R / RW segments, RELRO, NX stack) |
| `cnd4` | `#5723` candidate: stock flags + `-Wl,-z,noseparate-code -Wl,-z,max-page-size=0x200000` + `.rodata.zzpad` (`0x48000`), left uncollapsed | none: `.rodata` and ELF headers merged into the single RX LOAD |
| `cnd2` | same `#5723` candidate, first 2 MiB collapsed | `FilePmdMapped: 2048 kB` at `0x400000` |
| `alt4` | protection-preserving `#5248`-style layout: stock flags + `-Wl,-z,separate-code -Wl,-z,max-page-size=0x200000` + `.text.zzpad` (`0x100000`), left uncollapsed | none; separate R / RX / R / RW segments and RELRO kept |
| `alt2` | same protection-preserving layout, first 2 MiB of RX (file offset `0x200000`, vaddr `0x600000`) collapsed | `FilePmdMapped: 2048 kB` at `0x600000` |

Each arm has four fresh copies (`c0`..`c3`) created with real writes, equal-length paths, all first-2-MiB pages
resident in the page cache before timing. `cnd2`/`alt2` were collapsed with `MADV_COLLAPSE`; smaps of a live compile
confirm `FilePmdMapped: 2048 kB` for `cnd2`/`alt2` and `0` for `stck`/`cnd4`/`alt4`
(`arm_*_smaps.txt`). Per corpus, every arm/copy got two warm-up compiles, then three interleaved rounds of whole-core
counters on CPU 2 (`perf stat -a -C 2 -e cycles:u,cycles:k,instructions:u,instructions:k,page-faults -- taskset -c 2
spawnn2 N BIN ARGS`). `N` is `2000 intx, 1000 hello, 150 lvm, 80 shell, 30 sqlite, 25 radbin, 20 lnk, 8 raddbg,
25 lua, 10 musl`. That is 600 measured samples; all five arms produced byte-identical objects on all ten corpora
(1,377 units per arm, 6,885 matching object hashes; `objects_identity.tsv`).

## Whole-core cycles per compile (mean of four copy medians; `sweep_summary.tsv`, `sweep_by_copy.tsv`, `raw_sweep.tsv`)

| corpus | stock | `cnd4` / stock | `cnd2` / stock | `alt4` / stock | `alt2` / stock |
|---|---:|---:|---:|---:|---:|
| `int x;` | 363,321 | 354,339 (**0.975×**, −2.5%) | 288,209 (**0.793×**, −20.7%) | 362,842 (0.999×) | 313,329 (0.862×, −13.8%) |
| hello (`<stdio.h>`) | 1,419,619 | 1,427,165 (**1.0053×**, +0.5%) | 1,325,423 (0.934×, −6.6%) | 1,438,486 (**1.0133×**, +1.3%) | 1,354,121 (0.954×, −4.6%) |
| Lua `lvm.c` | 9,706,952 | 9,681,586 (0.997×) | 9,561,331 (0.985×, −1.5%) | 9,692,885 (0.999×) | 9,584,993 (0.987×, −1.3%) |
| sqlite `shell.c` | 18,189,950 | 18,211,666 (**1.0012×**, +0.12%) | 18,067,513 (0.993×, −0.7%) | 18,255,174 (**1.0036×**, +0.36%) | 18,114,603 (0.996×, −0.4%) |
| `sqlite3.c` | 49,301,691 | 49,358,561 (**1.0012×**, +0.12%) | 49,104,769 (0.996×, −0.4%) | 49,434,448 (**1.0027×**, +0.27%) | 49,241,548 (0.999×, −0.1%) |
| raddebugger `radbin_main.c` | 52,678,183 | 52,641,847 (0.999×) | 52,332,919 (0.993×, −0.7%) | 52,746,457 (**1.0013×**, +0.13%) | 52,450,536 (0.996×, −0.4%) |
| raddebugger `lnk.c` | 67,142,915 | 67,218,252 (**1.0011×**, +0.11%) | 66,761,603 (0.994×, −0.6%) | 67,348,213 (**1.0031×**, +0.31%) | 66,966,301 (0.997×, −0.3%) |
| raddebugger `raddbg_main.c` | 184,539,555 | 184,295,731 (0.999×) | 183,820,083 (0.996×, −0.4%) | 184,692,975 (1.0008×) | 183,872,353 (0.996×, −0.4%) |
| Lua 33 units, one process | 42,972,882 | 43,156,252 (**1.0043×**, +0.43%) | 42,724,022 (0.994×, −0.6%) | 43,160,233 (**1.0044×**, +0.44%) | 42,889,143 (0.998×, −0.2%) |
| musl 1,336 units, one process | 143,227,678 | 143,592,641 (**1.0026×**, +0.25%, copy spread 1.46%) | 141,674,202 (0.989×, −1.1%) | 143,167,408 (1.000×) | 142,236,619 (0.993×, −0.7%) |

Copy-median spreads for stock are 0.12% to 0.88%. Absolute cycles are higher than #5673's `611c174` baseline (stock
`int x;` 314,342 there); this run is against current `main` `6929515dc` with the same-commit stock, and every ratio
above compares arms built from that same tree. The issue's reported 20 K to 37 K uncollapsed penalty on `int x;`,
`hello` and `lvm.c` is **not** reproduced under four-copy control: `cnd4` is faster on `int x;` and `lvm.c`, slower on
`hello` (+0.53%, all four copies above the stock range), and slower on `shell.c`, `sqlite3.c`, `lua`, `musl`,
`lnk.c`; `alt4` is slower on `hello` (+1.33%), `lua` (+0.44%), `shell.c`, `sqlite3.c`, `lnk.c`, `radbin` and
`raddbg`. **The uncollapsed fallback is slower than stock on `hello` for both candidates and on `lua` for both, so the
gate's uncollapsed-fallback condition fails.** On a host without `CONFIG_READ_ONLY_THP_FOR_FS` or on a refusing
filesystem this is the shipping path.

## Collapse cost (`collapse-cost` measurements)

Direct `MADV_COLLAPSE` cycles/instructions were counted with `perf_event_open` around the syscall (`madvise_cost.c`,
`madvise_direct_costs.txt`):

| operation on the candidate file | result | cycles | instructions |
|---|---|---:|---:|
| ask when already collapsed (slope, 1001 → 100001 asks) | rc=0 | **1,672 cycles/ask** | 4,714 insns/ask |
| fresh, untouched mapping, first ask | `EAGAIN` (11) | 2,952,989 | 6,188,050 |
| same file, next process, one ask | rc=0 | 981,013 | 899,137 |
| fresh copy, pages already touched/resident, one ask | rc=0 | 1,287,048 | 1,669,022 |
| balanced fresh helper pairs, touch-only vs touch+collapse (8 pairs, `install_collapse_pairs.tsv`) | incremental median | **+1,280,783 cycles** (mean +1,290,041) | — |

The last line is the collapse step's cost where an install step would run it: 4.29 M total cycles / 3.95 M kernel
cycles for touch+collapse against 3.01 M total / 2.68 M kernel for touch-only (the helper process and touch cost cancel
in the pair). Direct collapse on resident pages is 1.29 M cycles, matching the paired helper difference.

Self-request by each process, measured with two entry wrappers that differ only in the 2-byte `syscall` vs
2-byte NOP at the entry (`askA_ask`/`askA_nop`; identical layout, program headers and symbol addresses):

- **Already collapsed, steady state** (`ask_steady_intx.tsv`, 6 collapsed copies × 4 rounds × 2000 `int x;`
  compiles): `ask` mean 293,438 cycles vs `nop` 288,824 cycles = **+4,614 cycles/compile (+1.60%)** just for asking
  again, on top of the collapsed compile.
- **First compile from a fresh, page-cache-warm uncollapsed file** (`self_ask_transition_intx.tsv`, 8 pairs):
  `ask` median 1,672,216 vs `nop` 506,704 cycles, paired median difference **+1,159,408 cycles** (mean +1,187,161;
  all 8 pairs positive). The request collapses on that first compile: after step 1 the `ask` copy reports
  `FilePmdMapped: 2048 kB`, while `nop` stays `0` (verified in the same sequence; `verify.sh`/seq3).
- **Second and third compiles** on the same files: `ask` 414,096 vs `nop` 461,828 (paired median −59,912) and
  `ask` 389,904 vs `nop` 459,756 (paired median −63,822): once collapsed, `int x;` saves ~60 K cycles per compile, more
  than the +4.6 K asking cost.

Break-even compiles per newly built binary (`break_even.tsv`, using the 1.29 M collapse cost; with the measured
in-situ ask cost added):

| corpus | saving/compile | compiles to amortize collapse | with per-process ask |
|---|---:|---:|---:|
| `int x;` | 75,112 | 17.2 | 18.3 |
| hello | 94,196 | 13.7 | 14.4 |
| Lua `lvm.c` | 145,621 | 8.9 | 9.1 |
| sqlite `shell.c` | 122,437 | 10.5 | 10.9 |
| `sqlite3.c` | 196,923 | 6.6 | 6.7 |
| `radbin_main.c` | 345,265 | 3.7 | 3.8 |
| `lnk.c` | 381,312 | 3.4 | 3.4 |
| `raddbg_main.c` | 719,473 | 1.8 | 1.8 |
| Lua 33 units | 248,860 | 5.2 | 5.3 |
| musl 1,336 units | 1,553,476 | 0.8 | 0.8 |

A fresh file that has not had its pages faulted yet makes its first ask pay 2.95 M cycles and fail `EAGAIN`; a
refusing filesystem (`EINVAL`, exercised with a dirty shared writer) returns cheaply but leaves the padded fallback
active. A rewritten binary loses its collapsed page-cache folio and repeats the first-run cost.

## Decision

**NO-GO: do not change the production build to ship the 2 MiB text layout.** The candidate fails the gate's
uncollapsed-fallback condition (`hello` +0.53% for `#5723`, `lua` +0.43%; the protection-preserving alternative is
worse on `hello` +1.33% and still positive on `lua`, `shell.c`, `sqlite3.c`, `lnk.c`, `radbin`, `raddbg`), and the
protection-preserving alternative does not recover the loss. Collapse is not free: doing it costs ~1.29 M cycles per
binary, asking when it is already done costs ~4.6 K cycles/process in situ (~1.67 K cycles alone), and the first
compile on a fresh file pays ~1.16 M more than not asking. Break-even needs 14–18 fresh compiles on small units
(0.8–10.9 on the large units), which a build that writes a fresh compiler file and runs only a few compiles does not
have. The `#5723` candidate also changes segment protections (`-z noseparate-code` makes ELF headers and `.rodata`
executable in the RX LOAD); the protection-preserving `#5248`-style layout keeps the stock R/RX/R/RW segment flags,
RELRO and NX stack, but still fails the fallback gate and has smaller gains (`int x;` −13.8% vs −20.7%, hello
−4.6% vs −6.6%). No production build is modified here; this record and the accompanying documentation decision PR
recommend leaving the stock layout and closing the 2 MiB-text candidate.

Reproduction: scripts are in `scripts/` (`build.sh`, `setup_arms.sh`, `sweep.sh`, `madvise_cost.c`, `thpfile.c`,
`build_ask.sh`, `ask_measure.sh`, `seq5.sh`, `verify.sh`); raw per-sample rows and summary TSVs are beside this README.
