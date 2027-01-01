# Layout trials

The first re-link passed all 32 startup timing decisions versus its matched private scanner. It failed six direct ctest220 fault comparisons. No broad equivalence or eight-corpus qualification followed that failure.

## Separating shared code from placement

Both arms start from the [clean reproduction](REPRODUCTION.md). `s` denotes a shared scanner and `p` a private optimizer scanner. In each trial, the direct object and pad object are identical between arms. They use the two optimizer objects built from the same inherited profiles as packed and paired, respectively. All eight pads use one fixed order per arm and a common linker rule. The scripts do not change the walkers or compiler code.

Neon's [first placement](build/trial1) moves SFrame unwind metadata behind the exception frames. The first read-only 64 KiB of the executable then has room for lexer tables beside the ELF header. The optimizer constants occupy a separate aligned region. The linker keeps the direct and optimizing code contiguous in that order. The offset pad moves both. Only the subsequent libc code starts afresh on a 64 KiB boundary. A separate [placement check](holds/places-t1.log) follows the actual active routines.

The two symbol lists start with the pad and startup state. They bring together the entry points, memory primitives, tile scanner and exported lexer wrappers. The trained direct order governs most other functions. Less frequently used functions reachable from the shared interface come before the hotter ones at the boundary with optimizer text. Both optimizer lists pull forward the same startup roles when present, then follow their own training order. Profile entries refer to the symbols emitted by the pinned LLVM version. The lists are build inputs, not portable source-level rules.

| t1s / t1p | Worst ratio | Pad | Maximum Δ faults/file | Positive pads |
|---|---:|---:|---:|---:|
| Direct, `int x;` | 1.009102 | 2640 | 0 | 0 |
| Direct, unbatched ctest220 | 1.007234 | 3168 | +0.006818 | 6 |
| Optimized, `int x;` | 1.001785 | 3696 | 0 | 0 |
| Optimized, unbatched ctest220 | 0.996881 | 2640 | −1.610227 | 0 |

[Tiny wall and cycle intervals](tables/tiny-cells.tsv) · [Integer decisions](tables/startup.tsv) · [Rebuild check](build/fresh-layouts.log)

At equal direct layout, the timed fault difference can be a fraction of a fault over 220 processes, with either sign. We retain it. Fixed-address child probes can show identical counts while the normal ASLR comparison still has positive differences. We did not repeat any timed cell to obtain a better fault count.

## Finding a margin

[Trial 2](build/trial2) retains most of the hottest optimizer order. It groups tile movement, phrase-table helpers, libc re-entry and the include path with their callers. The [screen](tables/screen.tsv) uses its exact function profiles for every arm. In both batches `g` is this unchanged Trial 2. The [first six alternatives](build/alternatives) change the location of optimizer constants or coalesce strings. Some apparent relative gains came with *higher absolute counts* on both sides. For example, grouping all numeric constants before the direct strings (`a`) cost roughly one direct ctest220 fault per file on the shared side and two on the private side versus `g`. We discarded that grouping.

The second batch uses the same fixed executable order. It varies which named lookup tables, dispatch tables, short identifier tables and switch tables are adjacent to the lexer's direct data and string literals. All linker inputs are under [build/alternatives](build/alternatives), including the exact shared and private executable hashes. The 64 KiB regions are a property of the observed kernel and mappings. The eight offsets test instruction placement with a fixed data policy.

[Layout k](build/alternatives/k.ld) puts the optimizer's lexer, preprocessor and lookup tables ahead of the direct builtin data and strings. It clusters the direct option, initialization, short-name and lowering tables before the remaining cold tables. With a single scanner, fewer optimizer tables precede this group. The direct driver can touch a different set of regions even though its object did not change. The second batch's mean direct ctest220 child counts were 49.039 for the shared layout and 49.301 for its private control, versus 49.303 and 49.293 in `g`. Direct `int x;` was close to unchanged in the shared build while the private build added about one fault. This is a placement effect on the denominator. The optimized ctest220 child mean for `k` was 143.101, higher than the shared `g` at 142.827. Optimized `int x;` was close to tied in `k`. Those signals need the measured comparison.

### Recreate the screen

The [Makefile](Makefile) takes the exact [first](build/trial1) and [second](build/trial2) symbol orders as input. On the build host after the packed and paired steps of [REPLAY.md](REPLAY.md), use a fresh lab without any of the layout output folders.

```sh
cores -n 1 -- make -f "$rec/Makefile" LAYOUTS="t1 g k a b c d e f h i j l m n o p q r s" layouts
```

[All 320 linked image hashes](build/fresh-layouts.log) reproduced with the second clean build. To run the official short comparison, copy the programs into their corresponding directories under `bins` on the 9700X. Place the checksum lists from `build/` or `build/alternatives/` at the stage root. Use `t1s:cc t1s:shared t1p:cc t1p:embed` with `places-script` for trial 1, and the same pattern for any other pair. Pass the corresponding [registration](pairs.tsv) to `tools/small`.

For the fault screen use a separate `pools` or `tables` subdirectory of the stage. Copy each layout's `bins/ARM/pPAD/buster-cc`, `ARM.sha256`, and the same seven-byte `int.c` under 32 different names `int/01.c` through `int/32.c`. Create `list` with their absolute paths, in order, and `sha256sum list > list.sha256` in that directory. The unbatched list is the launcher's verified `small/list` at the stage root. Check all hashes first. One grant per level and series used CPU 2, normal ASLR, the archived `tools/fault-child` and fresh outputs. In pad order, take `gabcdef` in pools and `ghijklmnopqrs` in tables. For each letter take the private arm then the shared one, and for each program run ctest220 followed by 32 independent `int x;` files. For direct use `prefix=00`, `ptrs=2`. For optimized use `prefix=E2`, `ptrs=1`. For the two jobs set `count` to 220 and 32. The launcher's invocation inside the grant was

```sh
env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
    ../tools/fault-child --bin "$file" --list "$list" \
    --expect-list-sha256 "$(cut -c1-64 "$list.sha256")" --expect-count "$count" \
    --out "$work/u.o" --prefix "$prefix" --pad-ptrs "$ptrs" --pad-bytes 40 \
    --verify --report-rusage
```

`work` is an empty temporary directory on /dev/shm. Each [raw block](screen) starts with the level, job, pad and arm, then stdout and stderr. [The C reader](tools/screen.c) validates order, job counts, stack parity per pair, child fault totals, zero major faults and complete streams. It reads 161,280 children. The first setup [stopped before launching anything](holds/pool-screen-0.log) because a wildcard included the list digest in the binary directory. The corrected setup checks it in the parent directory. This ordered, single-observation screen ranks candidates. It supplies no time verdict. The deciding comparisons always use fresh physical copies and both orders.

## K and the joint screen

With normal ASLR, [K](build/alternatives/k.ld) passed all 32 timings against its own matched two-lexer link. It saved 0.237–0.246 direct and 1.450–1.592 optimized faults per file on unbatched ctest220. The worst time ratios were 1.006705 and 0.998079 respectively. Direct `int x;` also passed. Optimized `int x;` added **0.25 faults at 0 and 0.125 at 2112**. The first estimates were within 1.01, so both fault increases stand. K did not advance.

The third child screen uses Neon's subsequent optimizer placement. Its [input orders](build/early) are the initial version, before the tie correction in [review](REVIEW.md). The letters `tuvwxyz` denote the original trial and its combinations with the direct data orders i, j, k, h, l and p, in that order. The [two linker scripts per letter](build/alternatives) fix all positions by policy across pads. Repeat the same child probe as above with the directory name `joint`, paths in the [joint files](screen/joint), and these seven letters. A [setup failure](holds/joint-install.log) identified an absent manifest. We checked the original digest list from the build machine [before running](holds/joint-verified.log). Across all three screens there are 217,728 child results.

The first W and its tie-corrected version were set aside during review. Both remain distinct from the final release. Repeat their [clean links](build/fresh-joint.log) and the other third-series programs with `LAYOUTS="stable t u v w x y z"` in the previous Make command. The registered names for stable are `single` and `double`. The release order is the tie-corrected one, with a different choice of [read-only sections](build/release).

The [normal startup measurements](tables/tiny.tsv) now include both discarded W pairs. The early W links peaked at 1.005482. The deterministic pair peaked at 1.008965. Both comparisons had lower startup fault counts per file at every pad. We finished the in-flight short tests for the record. Neither pair advanced after review. The subsequent [Trial 4](README.md) uses exactly the deterministic function order and the corrected table ownership.

[Neon's pilot data](pilots/README.md) include all 45 preserved development timing streams, 440 child-probe pairs and the retained fault traces. The separate [pilot replay](pilots/Makefile) uses the original stock reader. It documents the abbreviated schedules and the corrected Trial 3 order separately from the normal-ASLR startup results.
