# Branch sizing on small functions (buster#2946, PR buster#3378)

[buster#2946](https://github.com/buster14a/buster/issues/2946) asks for branch
sizing's vector ranks phase, and the write after it, to stop losing to the
removed scalar path's figures on small functions. This record holds the 9700X
measurements behind [buster#3378](https://github.com/buster14a/buster/pull/3378)
and the variants that were tried and dropped.

## Setup

- Host: benchpress (Ryzen 7 9700X), every run under
  `~/buster-fast-bench/exclusive.sh` with `EXCLUSIVE_OWNER=claude-2946`, each
  `taskset -c 2`, Release builds by `./build.sh --config Release` with the
  9700X job's toolchain (Clang 23.1.4).
- Base: buster `9d927943` (`origin/main` when the branch was cut).
  PR: the branch's source at `10c1da90`
  (`claude/branch-sizing-small-2946`). The measured tree was `bb77b265` with
  that commit's change applied; its `branch_sizing.c` differs from
  `10c1da90`'s in two comments alone, the code being identical, and
  `logs/pr-compiler.txt` has the executable's hash.
- `benchmark-branch-sizing` with no arguments: every row, medians of 21
  samples. Three processes each, base and PR interleaved
  (base-1, pr-1, base-2, …), so a change in the host's state hits both.
  `logs/bench-base-*.log` and `logs/bench-pr-*.log` keep each process's whole
  output, with `/proc/loadavg` and the busiest processes before and after it,
  inside the lock.
- The tables below are medians over the three processes, in cycles per branch.
- The scalar columns are from
  [scalar-paths-removal-2924-2026-11-17](../scalar-paths-removal-2924-2026-11-17/c-branch-sizing-gate),
  #2924's gate, which measured `size_branches_scalar`'s phases on main
  `0e8342dd7` before the scalar path was removed.

## What the PR changes

- The ranks' table is built in registers for functions of fewer than 512
  records (at most 16 entries, a register's dwords), without the byte map, its
  `memset`, its store per branch or the gathers of the table just stored.
  Functions of up to 16 branches count each rank directly instead of looking
  it up.
- Setup no longer copies D0 into the displacement column (the rounds write it,
  and the write reads it only after a round) and no longer zeroes the round
  before's prefix sums (only the worklist reads them).
- A function no branch grew in skips the offsets pass and takes the write's
  displacements from D0.

## Whole path and the caller's path

`size_branches` is sizing alone; `size_encode` is sizing and the final encode
in one timed interval, what the code generator pays.

| Row | `size_branches` base → PR | `size_encode` base → PR |
| --- | --- | --- |
| tier0-40 | 66.25 → 63.16 (−4.7%) | 103.83 → 100.67 (−3.0%) |
| tier0-250 | 41.97 → 41.70 (−0.6%) | 69.97 → 69.40 (−0.8%) |
| tier0-2000 | 37.87 → 38.04 (+0.4%) | 66.65 → 67.32 (+1.0%) |
| tier0-10000 | 40.31 → 40.19 (−0.3%) | 69.34 → 69.39 (+0.1%) |
| tier0-mix | 54.69 → 52.46 (−4.1%) | 88.48 → 85.54 (−3.3%) |
| optimized-40 | 55.74 → 52.73 (−5.4%) | 84.47 → 81.37 (−3.7%) |
| optimized-250 | 35.95 → 36.01 (+0.2%) | 57.68 → 57.33 (−0.6%) |
| optimized-2000 | 33.15 → 33.25 (+0.3%) | 54.71 → 55.67 (+1.8%) |
| optimized-10000 | 35.21 → 35.05 (−0.5%) | 57.25 → 57.23 (−0.0%) |
| chain-forward | 194.32 → 194.73 (+0.2%) | 241.99 → 241.98 (−0.0%) |
| chain-backward | 195.38 → 195.66 (+0.1%) | 242.97 → 242.84 (−0.1%) |

The 40-record rows and the mix of sqlite3's -O0 function sizes, which is where
#2946 says most of a compile's functions are, gain 4.1 to 5.4% of sizing and
3.0 to 3.7% of the caller's path. The two 2000-record rows' `size_encode` is
1.0 and 1.8% slower while their sizing is within 0.4%; the encode's own code is
untouched, so that is the unit's code placement, not a change in its work.

## Phases

The benchmark times a phase as the difference between a run through it and a
run that stops before it, so a phase holds the stores of the phases before it
that have not reached the cache. Base → PR, with #2924's scalar figure in
brackets:

| Row | ranks | write |
| --- | --- | --- |
| tier0-40 | 5.34 → 4.15 [2.68] | 8.10 → 7.24 [2.96] |
| tier0-250 | 3.87 → 2.01 [5.01] | 2.70 → 2.77 [2.54] |
| tier0-2000 | 2.87 → 2.92 [4.91] | 1.94 → 1.87 [1.66] |
| tier0-10000 | 2.95 → 2.93 [5.13] | 2.62 → 2.61 [2.61] |
| tier0-mix | 4.72 → 3.26 [6.99] | 4.67 → 4.80 [3.11] |
| optimized-40 | 6.23 → 4.73 [3.38] | 6.64 → 6.49 [2.02] |
| optimized-250 | 3.62 → 2.07 [4.16] | 2.69 → 2.44 [3.12] |
| optimized-2000 | 2.63 → 2.67 [4.07] | 1.93 → 1.92 [2.69] |
| optimized-10000 | 2.78 → 2.74 [5.58] | 2.53 → 2.54 [2.77] |
| chain-forward | 3.34 → 3.41 [5.87] | 2.68 → 2.67 [2.68] |
| chain-backward | 3.35 → 3.44 [5.64] | 2.73 → 2.68 [2.91] |

Ranks is below the scalar figure in nine of the eleven rows; the two 40-record
rows stay above it. The write is at or below it in six rows and above it on the
40-record rows and the mix. So #2946's "done when" is not met and the issue
stays open.

Two measurements separate a phase's own work from the stores it inherits:

- A variant that moved the growth columns and the first prefix sums out of
  setup into a pass of their own, after it, left the same ranks code reading
  1.2 to 1.5 cycles per branch on the 40-record rows. The 2.6 cycles that
  moved with those stores were setup's, paid in the ranks interval. That pass
  cost the functions of 250 records 2% of the whole path (41.03 against 42.89
  on tier0-250, 35.48 against 36.59 on optimized-250), so it is not in the PR.
- A variant that ends every run with an `mfence`, so each phase pays only for
  its own stores, left the 8-branch write (below) at 3.6 to 3.9 cycles per
  branch on the 40-record rows, against 3.5 to 3.8 without the fence: the
  write's own passes of stores, not stores inherited from earlier phases.

## Variants tried and dropped

Single processes, medians of 21 samples, measured against the same base.

- **The write 8 branches a pass**, with the lanes past the last branch storing
  to sink records so that every pass stores 8. The write's loop ends at a
  branch the predictor misses 0.64 times per 40-record function, since their
  branch counts vary; perf counted 836,000 extra mispredicts over the pool
  against 48,000 with the fixed-width passes. It took 0.3 cycles per branch
  off the write phase and 1.4 to 3.5% off sizing on the 40-record rows, but
  `size_encode` was 1 to 5% slower in nine of the eleven rows (tier0-mix 91.52
  against 88.80, optimized-250 60.28 against 57.53):
  `logs/variant-8-branch-write-1.log`.
- **The write leaving the forms alone** where no branch grew (the displacements
  alone, from D0). Sizing was 1.5% faster and `size_encode` 5 to 6% slower on
  the 40-record rows (tier0-40 108.77 against 102.10), since the encode reads
  every record's form straight after:
  `logs/variant-loop-write-no-forms-1.log`.
- **A 2-byte mask of the jmps per 16 branches** in place of setup's
  growth-if-long column, expanded by the rounds. Slower in every row measured
  (tier0-40 60.80 against 60.28, tier0-250 41.36 against 41.03).
- **`branch_sizing_first_vector` inlined** into the driver, to see whether the
  deferring pass's cost was its call and loop setup. It was not: tier0-250
  stayed at 42.81 against 42.89.

## Correctness

`test-branch-sizing --cross-check` on the PR's build on benchpress: 404
functions printed as GNU as source, 404 compared, 404 the same, with 99,019
long branches; every other check 0 failed (`logs/cross-check.log`). The new
small-functions check (every record count up to 608, a branch every 1 to 4
records, far targets) fails 269 of its 17,667 checks on a one-lane mutation of
the register build that the random functions catch only 7 times.

## Direct target growth and isolated record writes

The complete compiler uses 16-lane target comparisons for functions with fewer than 512 records and at most 16 branches. It computes each target’s growth directly from the long branches. Only entry to the worklist requires numerical ranks. All-short functions with one packet scatter their final displacements during setup. The other functions count their long branches by packet and publish the final records in branch order.

The table gives the production benchmark’s median phase differences in cycles per branch. Each whole-path change divides candidate cycles by parent cycles for the same seed and takes the median of the three paired ratios. The archived scalar columns are the original three-process measurements. The executable baseline is cc7d4ffb4. Negative near-zero phase differences occur because two separate benchmark runs estimate each phase.

| Row | Scalar ranks | New ranks | Scalar write | New write | Sizing | Sizing and encoding |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | 2.39 | -0.14 | 3.13 | 2.23 | -7.834% | -3.955% |
| optimized-40 | 3.38 | -0.19 | 3.01 | 2.25 | -6.347% | -1.910% |
| tier0-250 | 5.60 | 1.94 | 2.82 | 2.53 | -0.620% | -0.636% |
| optimized-250 | 5.13 | 2.00 | 2.67 | 2.32 | -1.035% | -1.366% |
| tier0-2000 | 5.59 | 2.96 | 1.66 | 1.98 | -0.237% | +1.353% |
| optimized-2000 | 5.20 | 2.67 | 1.87 | 2.01 | +0.030% | +1.652% |
| tier0-10000 | 4.59 | 2.96 | 2.61 | 2.55 | -0.668% | -0.354% |
| optimized-10000 | 5.34 | 2.79 | 2.52 | 2.48 | -0.339% | -0.190% |
| tier0-mix | 7.49 | 1.05 | 3.75 | 2.77 | -2.265% | -1.566% |
| chain-forward | 5.87 | 3.34 | 2.68 | 2.70 | -0.169% | -0.082% |
| chain-backward | 5.64 | 3.38 | 2.91 | 2.66 | -0.072% | -0.041% |

The first replay runs both writers on identical prepared columns for every function. Its same-binary control uses the parent writer for both labels. The second replay also models the one-packet scatter for all-short functions, loading the already prepared record indices and displacements from memory. In the compiler these values are already in registers. Each replay resets the records, alternates order nine times per seed, validates every final form and displacement, checks the total long branches and records user cycles and instructions. The “packet” writer extracts form changes from a packet mask. The submitted “separate count” writer counts masks before storing.

| Row | Identical writer control | Both writers called, packet | Both writers called, separate count | With all-short scatter, packet | With all-short scatter, separate count |
| --- | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -1.136% | -0.131% | -0.192% | -20.406% | -24.405% |
| optimized-40 | -1.133% | +5.973% | +6.759% | -16.060% | -17.801% |
| tier0-250 | +0.098% | -1.505% | +0.614% | -3.494% | -1.803% |
| optimized-250 | +0.263% | -3.935% | -0.467% | -2.463% | -2.159% |
| tier0-2000 | -0.586% | -10.655% | -1.704% | -7.780% | -3.439% |
| optimized-2000 | -0.459% | -16.275% | -5.160% | -13.345% | -6.068% |
| tier0-10000 | -0.204% | -2.980% | +0.827% | -3.538% | -0.138% |
| optimized-10000 | -0.111% | -5.485% | +0.205% | -4.947% | +0.059% |
| tier0-mix | +0.663% | -3.943% | -4.613% | -8.103% | -5.879% |
| chain-forward | -2.089% | -4.413% | +2.158% | +5.112% | -0.084% |
| chain-backward | -1.317% | -5.733% | -3.395% | +4.596% | -2.022% |

The standalone builds use the production benchmark source with the same two candidate implementations. They measure how much whole-path results vary between the standalone and completely linked executables.

| Row | Packet sizing | Packet sizing and encoding | Separate count sizing | Separate count sizing and encoding |
| --- | ---: | ---: | ---: | ---: |
| tier0-40 | -6.803% | -3.346% | -7.535% | -3.931% |
| optimized-40 | -6.668% | -1.641% | -6.918% | -2.097% |
| tier0-250 | -0.762% | +1.041% | -1.170% | -1.574% |
| optimized-250 | -1.251% | -1.118% | -1.958% | -1.831% |
| tier0-2000 | -0.525% | -1.170% | -0.422% | -0.811% |
| optimized-2000 | -0.332% | +1.660% | -0.543% | -0.542% |
| tier0-10000 | -0.347% | -0.756% | -0.743% | -0.398% |
| optimized-10000 | -0.085% | -0.592% | -0.424% | -0.172% |
| tier0-mix | -2.568% | -2.138% | -2.728% | -2.332% |
| chain-forward | -0.247% | -0.183% | -0.175% | -0.169% |
| chain-backward | -0.112% | -0.434% | -0.169% | -0.107% |

Five paired rounds measured three fresh full debug compilations per executable in every round. Each candidate produced the same 1,371 debug objects, stdout and diagnostics at each tier. Each passed three seeded branch suites, including the GNU assembler byte comparison on 404 functions per seed, forced worklists, guarded inputs and scratch exhaustion.

| Corpus | Objects | Packet Tier 0 | Packet Tier 1 | Separate count Tier 0 | Separate count Tier 1 |
| --- | ---: | ---: | ---: | ---: | ---: |
| lua | 34 | +0.201% | +0.290% | +0.016% | +0.425% |
| sqlite | 1 | -0.071% | +0.173% | -0.243% | +0.203% |
| musl | 1336 | +0.069% | +0.115% | -0.163% | +0.363% |

All eleven rank phases cleared the archived scalar values. On both 40-record rows the isolated final write and the complete sizing-and-encoding path improved. The 2,000-record rows used more cycles for sizing and encoding in the shipping compiler, and all three whole Tier 1 compiles used more cycles. The direct-span change remains under qualification.

[Compiler patch, benchmark sources, GNU checks, object hashes and raw native samples](direct-target-growth.tar.xz)

## Counting long branches in the relaxation round

The stable round already has the mask of promoted branches for every packet. Counting the mask there removes a pass over growths before the final record stores. The complete compiler and two standalone builds measured the same eleven workloads against their respective parent. All percentages are medians of three paired seed ratios. The second standalone implementation also scatters final displacements and promotes the long record forms by masked gather and scatter.

| Row | Compiler sizing | Compiler sizing and encoding | Standalone sizing | Standalone sizing and encoding | Standalone scatter sizing | Standalone scatter sizing and encoding |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -4.116% | -1.075% | -6.398% | -1.848% | -4.636% | -2.410% |
| optimized-40 | -4.147% | +0.061% | -6.172% | -0.110% | -3.525% | -0.380% |
| tier0-250 | -0.455% | +0.636% | -1.573% | +7.224% | +3.106% | +11.936% |
| optimized-250 | -1.275% | -0.532% | -2.473% | +6.644% | +3.668% | +9.336% |
| tier0-2000 | -0.523% | +2.297% | -0.708% | -1.891% | +5.346% | +1.359% |
| optimized-2000 | -0.634% | +2.196% | -1.175% | -0.668% | +5.549% | +3.488% |
| tier0-10000 | -0.919% | +1.273% | -1.168% | -0.100% | +3.462% | +2.907% |
| optimized-10000 | -1.080% | +0.844% | -1.220% | -0.968% | +3.593% | +2.057% |
| tier0-mix | -1.400% | +0.151% | -2.851% | -2.147% | -0.171% | +1.152% |
| chain-forward | -0.334% | -0.148% | -0.113% | -0.194% | +0.658% | +0.556% |
| chain-backward | -0.210% | -0.049% | -0.246% | -0.185% | +0.936% | +0.759% |

The complete compiler improved sizing on every row. Sizing plus encoding still took more cycles on both 2,000-record rows. The six production comparisons below used five paired rounds of three processes and verified every debug object, stdout and stderr. The three GNU assembler comparisons matched on all 404 functions per seed.

| Corpus | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| lua | -0.160% | +0.174% |
| sqlite | -0.188% | +0.190% |
| musl | -0.035% | +0.149% |

[Round-count changes, benchmark commands, GNU comparisons, object hashes and raw timing logs](round-count.tar.xz)

## Offset updates from the paired rank table

Four further implementations use the recorded branch ranks while applying prefix growths to the final offsets. A complete compiler build used the rank-lane implementation, which loads the compact entry spanning two sixteen-record packets. Each value below comes from three locked 9700X pairs with seeds 1, 133 and 789. Ranks and write give cycles per branch from the benchmark’s phase subtraction. The original archived scalar columns use three measurements of the same workload.

| Workload | Sizing change | Sizing and encoding change | Ranks | Archived scalar ranks | Write | Archived scalar write |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -5.473% | -1.535% | -0.15 | 2.39 | 1.88 | 3.13 |
| optimized-40 | -5.114% | -0.475% | -0.18 | 3.38 | 2.12 | 3.01 |
| tier0-250 | -2.313% | -0.566% | 1.83 | 5.60 | 2.42 | 2.82 |
| optimized-250 | -2.520% | -0.774% | 1.89 | 5.13 | 2.17 | 2.67 |
| tier0-2000 | -1.342% | +1.254% | 2.91 | 5.59 | 1.68 | 1.66 |
| optimized-2000 | -0.965% | +1.377% | 2.66 | 5.20 | 1.69 | 1.87 |
| tier0-10000 | -1.362% | +2.352% | 2.93 | 4.59 | 2.42 | 2.61 |
| optimized-10000 | -1.338% | +0.960% | 2.74 | 5.34 | 2.38 | 2.52 |
| tier0-mix | -2.466% | -0.635% | 1.01 | 7.49 | 2.53 | 3.75 |
| chain-forward | -0.292% | -0.199% | 3.38 | 5.87 | 2.56 | 2.68 |
| chain-backward | -0.327% | -0.296% | 3.34 | 5.64 | 2.54 | 2.91 |

The standalone values compare each implementation and its same-binary-layout harness parent. Each pair of columns gives sizing followed by sizing plus encoding.

| Workload | Paired ranks size | With encode | Rank lanes size | With encode | Mark scan size | With encode | Byte adds size | With encode |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -6.377% | -2.036% | -5.183% | -2.748% | -5.922% | -3.910% | -6.725% | -3.637% |
| optimized-40 | -6.672% | -1.698% | -6.442% | -2.240% | -6.634% | -2.122% | -6.821% | -2.277% |
| tier0-250 | -2.540% | -2.008% | -2.896% | -1.966% | +0.119% | +1.955% | +0.190% | -0.730% |
| optimized-250 | -2.779% | -0.448% | -2.820% | -1.637% | -0.306% | -0.034% | +0.111% | -0.205% |
| tier0-2000 | -1.524% | -0.372% | -1.498% | -0.355% | +2.563% | +4.066% | +2.276% | +1.147% |
| optimized-2000 | -1.630% | -0.471% | -1.087% | -1.032% | +2.628% | +4.290% | +2.265% | +1.684% |
| tier0-10000 | -1.265% | -0.498% | -1.045% | +0.198% | +2.458% | +1.894% | +2.133% | +1.325% |
| optimized-10000 | -1.509% | -0.949% | -1.509% | -0.835% | +1.917% | +1.571% | +1.418% | +0.818% |
| tier0-mix | -2.876% | -1.538% | -2.924% | -1.726% | -1.285% | -0.599% | -1.619% | -1.810% |
| chain-forward | -0.360% | -0.236% | -0.231% | -0.219% | +0.787% | +0.736% | +0.813% | +0.583% |
| chain-backward | -0.429% | -0.480% | -0.394% | -0.623% | +0.669% | +0.365% | +0.567% | +0.131% |

Complete debug compilations ran five paired rounds of three processes. Both output streams and all 1,371 object hashes matched per tier. The complete compiler passed 17,667 branch-sizing checks and 4,609 further checks, with all 404 generated functions matching GNU as at each of three seeds.

| Workload | Tier 0 | Tier 1 |
| --- | ---: | ---: |
| lua | -0.132% | +0.013% |
| sqlite | -0.130% | +0.049% |
| musl | +0.172% | +0.075% |

[Source variants, build commands, all raw timings, GNU results and object hashes](paired-offsets.tar.xz)

## Paired ranks and cold expansion in complete compilers

The first complete compiler uses paired branch ranks. The second keeps those ranks and moves the uncommon expansion work out of the ordinary path. The benchmark runs the same seed on the same input for each executable, in alternating order, under the 9700X lock. Each change below is the median of three paired ratios.

| Workload | Paired ranks, size | With encoding | Outlined work, size | With encoding |
| --- | ---: | ---: | ---: | ---: |
| tier0-40 | -3.540% | +0.010% | -6.475% | -0.315% |
| optimized-40 | -3.114% | +1.569% | -4.411% | -0.269% |
| tier0-250 | -1.844% | -0.113% | -1.382% | +0.227% |
| optimized-250 | -2.745% | -1.240% | -2.095% | -0.600% |
| tier0-2000 | -1.025% | +1.648% | -1.451% | +2.485% |
| optimized-2000 | -1.178% | +1.154% | -1.419% | +1.197% |
| tier0-10000 | -1.166% | +2.293% | -1.244% | +2.078% |
| optimized-10000 | -1.395% | +1.108% | -1.416% | +1.308% |
| tier0-mix | -2.423% | +0.404% | -2.590% | -0.892% |
| chain-forward | -0.293% | -0.268% | -0.518% | -0.400% |
| chain-backward | -0.459% | -0.276% | -0.215% | -0.280% |

The whole builds used five rounds of three processes. Both compilers produced the same debug objects, standard output and diagnostics on all six workloads.

| Corpus | Paired Tier 0 | Paired Tier 1 | Outlined Tier 0 | Outlined Tier 1 |
| --- | ---: | ---: | ---: | ---: |
| lua | -0.047% | +0.109% | +0.175% | +0.281% |
| sqlite | -0.188% | +0.077% | -0.136% | +0.211% |
| musl | +0.017% | -0.108% | +0.112% | +0.067% |

Sizing followed by encoding matched or improved in 4 of eleven cells with paired ranks and 6 of eleven after outlining. Both complete binaries matched all 404 GNU as functions at each of three seeds and passed the protected-page column tests.

[Source, native checks and every raw timing](sizing-compiler-boundaries.tar.xz)

## Function boundaries in the isolated sizing harness

Four function-boundary arrangements were checked at three seeds against GNU as. All 404 functions at each seed matched for every variant. Each pair of columns below shows the change in sizing alone and in sizing immediately followed by encoding.

| Workload | Cold work size | With encode | Helper size | With encode | Small front size | With encode | Slim round size | With encode |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -7.138% | -4.079% | -6.521% | -3.589% | -7.265% | -3.891% | -6.910% | -4.069% |
| optimized-40 | -6.385% | -2.455% | -5.326% | -1.755% | -6.453% | -2.195% | -6.930% | -2.082% |
| tier0-250 | -1.721% | +0.910% | -1.530% | -1.476% | -2.250% | -1.456% | -2.238% | +0.504% |
| optimized-250 | -2.313% | -0.068% | -2.536% | -1.273% | -2.819% | -0.361% | -2.882% | +3.305% |
| tier0-2000 | -1.498% | +0.223% | -0.975% | -0.315% | -1.318% | -0.689% | -1.314% | -0.683% |
| optimized-2000 | -2.018% | -1.638% | -1.357% | -0.792% | -1.463% | -1.009% | -1.115% | -1.332% |
| tier0-10000 | -1.366% | -0.740% | -1.068% | -0.765% | -1.242% | -0.099% | -1.093% | -0.481% |
| optimized-10000 | -1.299% | -0.634% | -1.130% | -0.343% | -1.420% | -0.756% | -1.130% | -0.326% |
| tier0-mix | -3.008% | -1.583% | -2.646% | -1.526% | -3.198% | -2.440% | -2.685% | -1.675% |
| chain-forward | -0.221% | -0.070% | -0.231% | -0.227% | -0.129% | -0.145% | -0.195% | -0.202% |
| chain-backward | -0.261% | -0.345% | +0.015% | +0.148% | -0.210% | -0.193% | -0.230% | -0.369% |

[Source, native checks and every raw timing](sizing-outlined.tar.xz)

## Branch sizing with a small entry function in the complete compiler

The complete compiler retains paired branch ranks and keeps the table-based rank builder and vector offset writer out of line. Three interleaved parent/candidate pairs on the locked 9700X used seeds 1, 133 and 789. The emitted bytes matched GNU as for all 404 functions at each seed. The candidate improved sizing alone and sizing followed by encoding in all eleven workloads. Changes are median paired ratios.

| Workload | Sizing cycles/branch | With encoding |
| --- | ---: | ---: |
| tier0-40 | -6.893% | -3.207% |
| optimized-40 | -6.397% | -1.935% |
| tier0-250 | -1.810% | -1.109% |
| optimized-250 | -2.839% | -1.894% |
| tier0-2000 | -1.072% | -1.281% |
| optimized-2000 | -1.116% | -1.560% |
| tier0-10000 | -1.113% | -0.721% |
| optimized-10000 | -1.191% | -1.082% |
| tier0-mix | -3.122% | -1.039% |
| chain-forward | -0.237% | -0.285% |
| chain-backward | -0.429% | -0.312% |

Five paired rounds of three whole compiler processes under the same lock produced the same 2,742 debug objects, standard output and diagnostics. Five whole-compilation medians improved. Tier 0 SQLite took 0.063% more user cycles.

| Corpus | Tier 0 user cycles | Tier 1 user cycles |
| --- | ---: | ---: |
| lua | -0.053% | -0.313% |
| sqlite | +0.063% | -0.216% |
| musl | -0.141% | -0.372% |

The historical scalar phase measurements used three processes on the same CPU. Ranks and write are differences between benchmark phases, in core cycles per branch.

| Workload | Scalar ranks | Candidate ranks | Scalar write | Candidate write |
| --- | ---: | ---: | ---: | ---: |
| tier0-40 | 2.39 | -0.21 | 3.13 | 1.34 |
| optimized-40 | 3.38 | -0.26 | 3.01 | 2.02 |
| tier0-250 | 5.60 | 1.81 | 2.82 | 2.23 |
| optimized-250 | 5.13 | 1.94 | 2.67 | 2.05 |
| tier0-2000 | 5.59 | 2.93 | 1.66 | 1.70 |
| optimized-2000 | 5.20 | 2.68 | 1.87 | 1.72 |
| tier0-10000 | 4.59 | 2.95 | 2.61 | 2.39 |
| optimized-10000 | 5.34 | 2.75 | 2.52 | 2.37 |
| tier0-mix | 7.49 | 0.98 | 3.75 | 2.48 |
| chain-forward | 5.87 | 3.50 | 2.68 | 2.52 |
| chain-backward | 5.64 | 3.44 | 2.91 | 2.53 |

[Source, native checks and every raw timing](full-compiler-small-front.tar.xz)

## Updating branch form bytes during the final displacement write

All three variants reproduced all 404 machine-code functions from GNU as at each of three seeds. Three paired native 9700X measurements compare sizing and sizing followed by encoding. The variants reached parity in 10/11 and 9/11 rows for formhigh, 10/11 and 7/11 rows for formlow, 4/11 and 4/11 rows for writeknown.

| Workload | High form bits, size | With encode | Low form bits, size | With encode | Direct write, size | With encode |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -6.876% | -2.353% | -7.226% | -3.925% | -6.450% | -3.030% |
| optimized-40 | -6.673% | -2.197% | -6.469% | -2.245% | -5.338% | -1.308% |
| tier0-250 | -0.644% | -4.206% | -0.978% | -4.274% | +16.694% | +5.730% |
| optimized-250 | -1.249% | -0.940% | -1.499% | -0.895% | +27.005% | +17.085% |
| tier0-2000 | +0.000% | -0.222% | -0.262% | -0.311% | +17.120% | +5.867% |
| optimized-2000 | +0.483% | +0.649% | -0.121% | +0.254% | +32.659% | +17.422% |
| tier0-10000 | -0.546% | -0.285% | -0.646% | +0.454% | +13.768% | +4.230% |
| optimized-10000 | -0.626% | -0.137% | -0.853% | +0.017% | +29.408% | +15.850% |
| tier0-mix | -2.608% | +4.142% | -2.265% | -1.178% | +10.051% | +5.098% |
| chain-forward | -0.113% | -0.148% | +0.067% | +0.326% | -0.545% | -0.363% |
| chain-backward | -0.138% | -0.103% | -0.246% | -0.202% | -0.179% | -0.123% |

[Source, native checks and every raw timing](final-branch-form-controls.tar.xz)

## Writing just the relaxed displacements when every branch fits

All three variants reproduced all 404 machine-code functions from GNU as at each of three seeds. Three paired native 9700X measurements compare sizing and sizing followed by encoding. The variants reached parity in 11/11 and 11/11 rows for shortdisp, 11/11 and 10/11 rows for shortscalar, 9/11 and 6/11 rows for formpack.

| Workload | Vector displacement, size | With encode | Scalar displacement, size | With encode | Packed form, size | With encode |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -8.337% | -3.611% | -6.084% | -2.904% | -6.971% | -1.329% |
| optimized-40 | -6.391% | -2.360% | -6.487% | -2.330% | -6.372% | +1.370% |
| tier0-250 | -2.338% | -2.050% | -2.147% | -2.008% | +1.002% | -0.337% |
| optimized-250 | -2.934% | -0.984% | -2.844% | -2.544% | +1.934% | +0.407% |
| tier0-2000 | -1.578% | -0.844% | -1.183% | +0.701% | -1.071% | -0.546% |
| optimized-2000 | -1.238% | -0.652% | -1.299% | -0.488% | -0.694% | -0.054% |
| tier0-10000 | -1.263% | -0.568% | -1.288% | -0.071% | -1.932% | -0.810% |
| optimized-10000 | -1.413% | -0.428% | -1.023% | -0.771% | -1.696% | -0.719% |
| tier0-mix | -3.156% | -2.295% | -3.216% | -2.984% | -1.513% | +0.023% |
| chain-forward | -0.288% | -0.194% | -0.103% | -0.144% | +0.000% | +0.107% |
| chain-backward | -0.368% | -0.214% | -0.429% | -0.271% | -0.020% | +0.049% |

[Source, native checks and every raw timing](short-branch-displacement-controls.tar.xz)

## Writing just the short displacement in the full compiler

All 404 GNU assembler outputs matched at each of three seeds in the full binary. The build used fewer sizing cycles in 10 of the 11 workloads. Sizing followed by encoding won nine. The rank phase beat the historical scalar phase in all eleven, and the displacement write beat it in ten. On the 2,000-block Tier 0 row the displacement write took 1.68 cycles per branch against 1.66. The end-to-end per-size gate remains open.

| Workload | Sizing | Including encoding |
| --- | ---: | ---: |
| tier0-40 | -6.754% | -3.426% |
| optimized-40 | -5.135% | -2.218% |
| tier0-250 | -1.635% | +2.591% |
| optimized-250 | -2.509% | -1.568% |
| tier0-2000 | -1.209% | -2.191% |
| optimized-2000 | -0.844% | -2.230% |
| tier0-10000 | -0.870% | -1.001% |
| optimized-10000 | -1.270% | -0.598% |
| tier0-mix | -2.892% | -1.420% |
| chain-forward | -0.385% | -0.083% |
| chain-backward | +0.097% | +0.037% |

All 2,742 debug objects and both compiler streams matched in five paired rounds of three whole processes.

| Tier | Input | User cycles |
| --- | --- | ---: |
| lua | -0.198% | -0.289% |
| sqlite | +0.028% | -0.141% |
| musl | -0.356% | -0.331% |

[Source, native checks and every raw timing](short-displacement-whole-compiler.tar.xz)

## Complete branch-form writers with masked final lanes

Three candidate writers preserve the eight instruction operand and decoration bytes while updating the branch form and displacement. Their relaxation rounds must mask lanes beyond the final branch in both the production solver and the benchmark’s window comparison. Without that mask the comparison disagreed on generated function 5 at seed 1. With it all three writers matched GNU as on 404 functions for each of three seeds and passed the guarded-column cases. Each timing cell uses three seeds and 21 samples per seed. The table counts workloads at or below the corresponding reference median.

| Writer | Rank phase vs scalar | Write phase vs scalar | Sizing vs original | Including encode vs original | Sizing vs submitted | Including encode vs submitted |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| original | 9/11 | 4/11 | 11/11 | 11/11 | 0/11 | 0/11 |
| submitted | 11/11 | 10/11 | 11/11 | 11/11 | 11/11 | 11/11 |
| validform | 11/11 | 9/11 | 6/11 | 9/11 | 0/11 | 2/11 |
| validpair | 11/11 | 7/11 | 5/11 | 7/11 | 0/11 | 0/11 |
| validsplit | 11/11 | 7/11 | 7/11 | 8/11 | 1/11 | 1/11 |

The submitted writer took 1.68 cycles per branch in the Tier 0 2,000-record write against the historical scalar 1.66. The three alternatives took 1.96, 2.53 and 2.35 respectively. The submitted implementation had the fewest sizing cycles in ten workloads and tied or beat each individual alternative in at least ten. Its remaining write gate stays open.

[Source, GNU comparisons, reproducer and timing logs](masked-final-branch-forms.tar.xz)

## Preserving other operands during the final branch record write

The candidate copies an instruction record, updates its displacement and form, and writes the resulting record. All other operands and decoration bytes retain their input values. Three independent 404-function GNU assembler comparisons and 4,609 guard-page checks per seed passed for each alternative. The native standalone benchmark used 21 samples per seed and three seeds. On the remaining Tier 0 2,000-record row the submitted writer took 1.70, the explicit 128-bit add and blend took 1.90 and 1.90, and the copied record took 1.65 cycles per branch. The historical scalar write took 1.66. The copied record met both historical phase values for all eleven rows. Negative phase estimates on very small functions come from subtracting separately timed stages. The complete compiler measurement is a separate qualification.

| Workload | Scalar rank | Copied record rank | Scalar write | Copied record write |
| --- | ---: | ---: | ---: | ---: |
| tier0-40 | 2.39 | -0.15 | 3.13 | 1.99 |
| optimized-40 | 3.38 | -0.20 | 3.01 | 2.08 |
| tier0-250 | 5.60 | 1.86 | 2.82 | 2.27 |
| optimized-250 | 5.13 | 1.93 | 2.67 | 2.16 |
| tier0-2000 | 5.59 | 2.93 | 1.66 | 1.65 |
| optimized-2000 | 5.20 | 2.68 | 1.87 | 1.71 |
| tier0-10000 | 4.59 | 2.93 | 2.61 | 2.29 |
| optimized-10000 | 5.34 | 2.75 | 2.52 | 2.28 |
| tier0-mix | 7.49 | 1.05 | 3.75 | 2.51 |
| chain-forward | 5.87 | 3.41 | 2.68 | 2.49 |
| chain-backward | 5.64 | 3.40 | 2.91 | 2.51 |

[Source, protected cases, assembler checks and measurement logs](copied-branch-records.tar.xz)

## Full compiler qualification of copied branch records

Commit `748039f96a` passed the complete compiler comparison against the historical scalar rank and write phases at all eleven workload sizes. The Tier 0 2,000-record write tied scalar at 1.66 cycles per branch. Sizing alone and sizing followed by encoding also used fewer cycles than current main in all eleven rows. The two source files used by the full Release build match the PR commit by SHA-256. GNU as agreed on all 404 generated functions in each of three seeds.

| Workload | Candidate rank | Scalar rank | Candidate write | Scalar write | Sizing vs main | With encode vs main |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| tier0-40 | -0.19 | 2.39 | 1.86 | 3.13 | -6.899% | -2.774% |
| optimized-40 | -0.25 | 3.38 | 2.47 | 3.01 | -6.381% | -1.381% |
| tier0-250 | 1.78 | 5.6 | 2.37 | 2.82 | -2.034% | -1.248% |
| optimized-250 | 1.88 | 5.13 | 2.15 | 2.67 | -2.536% | -1.815% |
| tier0-2000 | 2.9 | 5.59 | 1.66 | 1.66 | -1.333% | -1.473% |
| optimized-2000 | 2.65 | 5.2 | 1.74 | 1.87 | -0.935% | -0.125% |
| tier0-10000 | 2.92 | 4.59 | 2.34 | 2.61 | -1.337% | -1.535% |
| optimized-10000 | 2.75 | 5.34 | 2.3 | 2.52 | -1.2% | -0.749% |
| tier0-mix | 1.05 | 7.49 | 2.54 | 3.75 | -2.688% | -1.506% |
| chain-forward | 3.41 | 5.87 | 2.52 | 2.68 | -0.17% | -0.345% |
| chain-backward | 3.37 | 5.64 | 2.52 | 2.91 | -0.005% | -0.025% |

The independent scheduling experiment retained the same final record representation. Explicit two-, four- and eight-way unrolling and the alternative growth arithmetic took 1.85, 1.78, 1.67, 1.76 cycles per branch on the target write. None improved the selected implementation.

[Native compiler and GNU results, phase timings and source](full-compiler-copied-records.tar.xz)

## Project builds with the copied branch record

Commit `748039f96` reproduced all 2,742 Lua, SQLite and musl objects and both compiler streams across complete Tier 0 and Tier 1 debug compiles. Each measurement used five rounds of four fresh processes under two labels for each compiler. The table gives median paired changes. All eleven isolated sizing workloads and all eleven with encoding used fewer cycles than main.

| Tier | Project | Wall time | User cycles |
| --- | --- | ---: | ---: |
| tier0 | lua | -0.575% | -0.553% |
| tier0 | sqlite | -0.111% | -0.108% |
| tier0 | musl | -0.100% | -0.354% |
| tier1 | lua | +0.013% | +0.005% |
| tier1 | sqlite | +0.008% | +0.082% |
| tier1 | musl | +0.292% | +0.168% |

[Complete compiler counters, object digests and commands](copied-record-project-compiles.tar.xz)

## Complete compilation of forward branches at both tiers

Six generated C functions per source contain conditional exits and forward targets at distances of seven and twenty-nine source blocks. All three inputs compiled at both tiers. Main and the PR emitted identical objects, output and diagnostics in each case. For every object, a separate C driver checked the result across 4,096 inputs against GCC. The sizes in the timing table give blocks per function.

Three locked rounds timed four fresh processes per executable alias and workload on a single 9700X core. The experiment created two new verified copies of each compiler in every round, rotated all three builds through every position, and included the unchanged timing driver under two labels. The tables give geometric means of paired round ratios against the fresh baseline copies. The final column reports the full range of the candidate’s three cycle changes.

| Workload | Elapsed time | User cycles | Retired instructions | Driver baseline cycles | Candidate cycle range |
| --- | ---: | ---: | ---: | ---: | ---: |
| Tier 0 8 blocks | +8.131% | -1.324% | -0.035% | -4.408% | -5.269% to +5.520% |
| Tier 0 64 blocks | -21.117% | +0.202% | -0.022% | +0.039% | -0.087% to +0.575% |
| Tier 0 256 blocks | -9.902% | +0.253% | -0.024% | -0.140% | +0.099% to +0.563% |
| Tier 1 8 blocks | -1.812% | +1.301% | -0.010% | +1.115% | +0.019% to +2.561% |
| Tier 1 64 blocks | -0.220% | -0.142% | -0.004% | +0.367% | -0.341% to +0.035% |
| Tier 1 256 blocks | +19.580% | +0.350% | -0.004% | +0.087% | -0.122% to +1.188% |

[Counter samples, output comparisons, tests and measurement scripts](full-forward-branch-inputs.tar.xz)
