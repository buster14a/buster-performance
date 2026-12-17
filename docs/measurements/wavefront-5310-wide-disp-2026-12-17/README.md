# Wavefront #5310: wide constant displacements, main vs head (PR #5333)

Source: base `972214c823a577a34f2f395fe4cd633c82a9c16e` (main, the PR's merge base), head
`105baf1bcf6bb432d69d4071beba0e8038db0616` (buster14a/buster PR #5333, merged as `bbaa943bf`).
Machine: Ryzen 7 9700X (`benchpress`), each run under `exclusive.sh`, one grant per run.

## Binaries

Built in a cloud container with Ubuntu clang 23.1.8, the same flags for both arms (`SHA256SUMS`):

```sh
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc -c tools/wavefront/wf_cc.c -o wf_cc.o
clang -O2 -c -DWF_PAD_BYTES=$P tools/wavefront/wf_pad.c -o pad$P.o        # P = 64, 1040, 2112
clang -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start pad$P.o wf_cc.o -o buster-wf-cc-p$P
clang -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc tools/wavefront/wf_driver.c -o buster-wf -lm   # --perf-stages
```

## Wall time (`wf_bench --pair`, median after itself, ms)

`bench.sh` (`logs/{sqlite3,raddbg_main,lua33,musl1336}.txt`), `musl2.sh` (`logs/musl1336_r2.txt`).

| Workload | base p64 / p1040 / p2112 | head p64 / p1040 / p2112 |
|---|---|---|
| sqlite3.c (15 rounds) | 8.535 / 8.518 / 8.528 | 8.537 / 8.565 / 8.550 |
| raddbg_main.c (11) | 38.587 / 38.541 / 38.438 | 38.488 / 38.490 / 38.496 |
| Lua 33-unit batch (11) | 7.872 / 7.834 / 7.814 | 7.820 / 7.868 / 7.834 |
| musl 1,336-unit batch (9) | 25.170 / 25.099 / 25.076 | 25.095 / 25.520 / 25.175 |
| musl 1,336-unit batch, re-run (11) | 25.217 / 25.129 / 25.189 | 25.185 / 25.522 / 25.254 |

## Counters

musl batch, `perf stat -r 5 -e cycles:u,instructions:u,branch-misses:u` (`logs/musl_perf_*`):

| Placement | base cycles | head cycles | base insns | head insns |
|---|---:|---:|---:|---:|
| p64 | 112.03 M | 112.41 M | 301.436 M | 301.349 M |
| p1040 | 113.01 M | 114.72 M | 301.437 M | 301.350 M |
| p2112 | 112.23 M | 112.65 M | 301.437 M | 301.350 M |

`buster-wf --perf-stages 5` (unpadded, `logs/stages_*`), pass 1, millions:

| Unit | stage | base cycles | head cycles | base insns | head insns |
|---|---|---:|---:|---:|---:|
| sqlite3.c | FILE_SCOPE + FUNC_BODY | 22.587 | 22.441 | 51.965 | 52.069 |
| sqlite3.c | ENCODE | 1.603 | 1.599 | 5.413 | 5.413 |
| raddbg_main.c | FILE_SCOPE + FUNC_BODY | 74.753 | 75.483 | 260.422 | 259.965 |
| raddbg_main.c | ENCODE | 4.878 | 4.816 | 17.126 | 17.126 |
| lvm.c | FILE_SCOPE + FUNC_BODY | 1.430 | 1.396 | 5.211 | 5.087 |
| lvm.c | ENCODE | 0.059 | 0.059 | 0.211 | 0.211 |
| lparser.c | FILE_SCOPE + FUNC_BODY | 0.547 | 0.545 | 1.618 | 1.618 |
| lparser.c | ENCODE | 0.037 | 0.037 | 0.121 | 0.121 |

## Reading

- Head retires no more instructions than base on the musl batch (−0.03% at every placement), and ENCODE is unchanged
  everywhere. Lowering instructions move by +0.2% (sqlite3.c), −0.2% (raddbg_main.c), −2.4% (lvm.c) and 0 (lparser.c).
  The only hot-path change is one 32-bit add-overflow check in the postfix loop's `.`. Clang laid out the loop around it
  differently, so lowering's instruction count moves in both directions.
- sqlite3.c, raddbg_main.c and Lua are within each arm's placement spread.
- musl's head-p1040 is +1.2% to +1.7% wall and +1.5% cycles in both runs, with fewer instructions. Head's other two
  placements are within 0.3% of base. That makes it a code-placement effect of that one layout. The mean over three
  placements is +0.6% wall.
- The PR merged at 18:42 UTC, before the counter runs finished. Removing auto-merge did not take it out of the queue.

## Gates and objects

`gates/gates.log`: `wf_gates` 9 of 9 on head (c-testsuite, Lua and RAD from `wf-ceiling-agy/corpora` and
`/dev/shm/graft-4991`). `gates/base.log`: main's gates run the same way, then every kept object compared. 1,966 of
1,968 are byte-identical. The other two are RAD radlink's wavefront and clang objects, which differ only in `__TIME__`.

An earlier `--perf-stages` run of raddbg_main.c in `bench.sh` hung holding the lock (its argument slice dropped the
last `-isystem` path) and was killed. `stages2.sh` re-ran it with the full flags and a timeout.
