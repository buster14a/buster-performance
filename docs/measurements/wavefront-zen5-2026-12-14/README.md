# Wavefront on one Zen 5 core

Measured on 14 December 2026 on the Ryzen 7 9700X at `benchpress`. The reference is
[`wavefront-engine` at 05b17d7e](https://github.com/buster14a/buster/tree/05b17d7e847c837cc717873a853509b14d57e257).
The measured change is [Buster f4fbca72](https://github.com/buster14a/buster/commit/f4fbca72ec81657793da8e592d0b7ad7c6b45787).
See [the compiler and source hashes](raw/match.zen5.txt) and [the final dense test hash](raw/redense.zen5.txt).

Mixed-table throughput more than doubled to **5.31 GB/s** after reducing the number of tokens
processed. The RAD asset file and a generated hex-only file both exceeded **10 GB/s**.
SQLite reached **0.968 GB/s**. Its frontend alone took nearly twice the total time that a
complete compile could spend at 5 GB/s.

## Fresh-process results

Each single-file sample starts the production static driver, reads a cached input, compiles it,
writes a relocatable object to tmpfs, and exits. The driver uses one thread. Each process
rebuilds from source. GB/s uses decimal bytes in the primary input per elapsed second. SQLite's
headers add work. RAD raddbg_main is a unity build and Lua and musl are batches, so their times are more
informative than a rate based on a single source file.

| Input | Rounds per pad | Base ms | New ms | Base GB/s | New GB/s | Paired time change | Range across pads |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Hex bytes | 25 | 7.491 | 3.977 | 5.669 | 10.680 | -46.68% | -47.24% to -46.40% |
| RAD fonts and icons | 25 | 0.692 | 0.615 | 9.147 | 10.297 | -10.90% | -11.00% to -10.15% |
| Mixed tables | 25 | 3.799 | 1.884 | 2.632 | 5.310 | -51.00% | -51.36% to -50.81% |
| Comments and inactive code | 25 | 2.192 | 2.006 | 4.561 | 4.986 | -8.46% | -9.89% to -6.42% |
| SQLite amalgamation | 25 | 9.955 | 9.823 | 0.955 | 0.968 | -1.26% | -2.95% to -1.17% |
| SQLite shell | 25 | 3.744 | 3.724 | 0.316 | 0.318 | -0.46% | -1.71% to -0.38% |
| Dense arithmetic | 25 | 11.331 | 11.226 | 0.706 | 0.713 | -0.63% | -1.08% to -0.39% |
| Macro expansion | 25 | 25.575 | 25.530 | 0.117 | 0.118 | -0.27% | -0.45% to +0.31% |
| FP and struct ABI | 25 | 7.486 | 7.442 | 0.267 | 0.269 | +0.09% | -0.91% to +0.34% |
| RAD raddbg_main | 13 | 39.946 | 39.648 | — | — | -0.72% | -1.27% to -0.66% |
| Lua batch (33) | 23 | 10.562 | 10.464 | — | — | -0.87% | -0.99% to -0.70% |
| musl batch (1,336) | 13 | 30.554 | 30.043 | — | — | -1.50% | -1.83% to -1.13% |

Each arm has three code placements, using 0, 1,040 and 2,096 bytes of padding.
The times are medians of the three placement medians. Throughput divides the source length
by this time. The percentage is computed separately. For each placement we take the median
of new time divided by base time in each interleaved round, then the median of those three
ratios. The range shows placement sensitivity. Negative percentages mean less time.
The small differences on macro-heavy and floating-point inputs straddle zero.
The SQLite and RAD unity-build differences are small enough that code placement matters.

Run `python3 summarize.py` here to check alternating order, sample counts, reported paired ratios
and the table. [The sample logs](raw) include the excluded first invocation of each arm.
[Machine details, corpus and binary hashes](raw/envcmd.zen5.txt) and the hot symbol addresses
for [base](raw/pads.base.txt) and [new](raw/static.zen5.txt) accompany them.

## What moved

- In the mixed-table profile, the lexer emitted 2,086,163 tokens instead of 3,914,333.
  The lexer samples ahead of its next step and compacts runs of comma-terminated hex bytes
  in overlapping 60-byte windows. A short probe that fails falls back to a long step.
  The count of original elements survives for unsized arrays.
- The decimal decoder processes 64 tokens in four 16-lane groups. It validates digits,
  offsets, sizes and leading zeros before committing any results. The interning stage went
  from 8.19 to 2.22 million cycles. Small flat records use field masks and shifts to form
  one output word. File-scope processing went from 3.64 to 1.22 million cycles.
  See the [baseline](raw/baseline.tables.txt) and [new](raw/tcheck.zen5.txt) profiles.
- When the first 8 KiB averages at least one comma per eight bytes, the large-file driver
  leaves rarely used tables demand-paged. This hint affects allocation only. For at least
  4 KiB of initialized data, the static driver writes the header and code, data, and trailer
  using `writev`. The memory driver retains its contiguous object.
- The lexer searches 128 bytes at a time for block-comment ends, skips groups of adjacent
  line comments, and checks for overlapping delimiters in inactive branches. The macro
  expander uses one vector copy loop for full and partial runs. The call parser compresses
  comma positions using both brace and parenthesis depths. On SQLite the measured function-body
  branch misses dropped from 448,440 to 430,970 and preprocessing misses from 97,600 to 83,190.

## SQLite and the 5 GB/s budget

The 9,507,037-byte amalgamation must finish in **1.901 ms** at 5 GB/s or **0.951 ms** at 10 GB/s.
At an illustrative 5.3 GHz that allows 10.08 or 5.04 million cycles including system work.
Actual boost frequency varies. Each row below comes from an independent run.

| Driver test | Base ms | New ms | Scope |
| --- | ---: | ---: | --- |
| [I/O](raw/io.zen5.txt) | — | 0.208 | Cached input and a fixed 2.40 MB output, 80 iterations |
| [Frontend](raw/front.zen5.txt) | 3.551 | 3.530 | Source in memory, lexing through structural masks, 32 iterations |
| [Warm full compile](raw/warm.zen5.txt) | 9.120 | 9.009 | Reads and writes included, 32 iterations |
| [Fresh process](raw/sqlite.zen5.txt) | 9.955 | 9.823 | Static compiler, interleaved as above |

Both warm builds wrote the same 2,174,816-byte object. The I/O test uses a different output size
and gives a comparison for this machine and cache state. It cannot establish a hardware ceiling.

| Warm stage, user cycles in millions | Base | New |
| --- | ---: | ---: |
| Lex | 9.406 | 9.599 |
| Intern | 4.431 | 4.332 |
| Preprocess | 6.518 | 6.289 |
| Structural masks | 0.313 | 0.316 |
| File scope | 2.325 | 2.331 |
| Function bodies | 25.136 | 24.808 |
| Encode | 1.548 | 1.550 |

[Base](raw/baseline.gauge.txt) and [new](raw/gauge.zen5.txt) use 14 iterations per pass.
The instrumented stage sum on the new build was 2.05% above the reference pass.
The new reference pass took 48.53 million user cycles and retired 104.13 million instructions
at 2.15 IPC for 681,548 tokens, 2,602 functions and 319,179 micro-ops.
The separate [fresh-process counter run](raw/cmdperf.zen5.txt) measured 49.54 million
user and 4.92 million kernel cycles. Kernel cycles varied substantially between runs.

In the instrumented run, function bodies accounted for **50% of user cycles, 59% of
branch misses and 72% of L1 instruction-cache misses**. That stage alone retired 44.1 million
instructions at 1.78 IPC. In a separate [branch-miss sample on the baseline](experiments/miss.txt),
`wf_lower_expr_complex` and `wf_lower_function_body_fast` together accounted for 21.7% of samples.
For the next iteration, keep the frequent cases small and measure instruction-cache misses
as well as branches. Adding a separate large specialization for every syntax pattern risks
increasing pressure on the instruction cache.

The warm frontend already exceeds the entire 5 GB/s budget. Even if function lowering were free,
the rest of the current pipeline would miss it. At a hypothetical sustained 4 IPC, a 10.08-million-cycle
budget allows about 40 million instructions before accounting for kernel work. This means cutting
well over half the instructions while also improving IPC. Changing layout alone cannot close the gap.

### What a redesign would have to save

In the 32-iteration full warm run the four frontend stages together took 3.691 ms,
lowering and encoding took 5.020 ms, and everything else took 0.298 ms.
A simple sensitivity calculation is `9.507037 / (0.298 + 3.691/F + 5.020/B)` GB/s,
where F and B are speedup factors. The breakdown is from the same full run throughout,
so the separately timed frontend figure above does not enter the calculation.

| Hypothetical frontend speedup | Lowering and encoding speedup | Full warm throughput |
| ---: | ---: | ---: |
| 1.00× | 2.00× | 1.46 GB/s |
| 2.00× | 2.00× | 2.04 GB/s |
| 5.00× | 5.00× | 4.66 GB/s |
| 5.44× | 5.44× | 5.01 GB/s |
| 13.35× | 13.35× | 10.00 GB/s |

These projections hold the residual fixed. At 5 GB/s with the same factor on both sides, the
frontend would have **0.68 ms** and lowering plus encoding **0.92 ms**. Starting a new process
each time adds another cost, particularly for the 10 GB/s target.

## Experiments to prioritize next

1. **Lower common statements in batches.** Start with the frequent assignment, call, comparison
   and return forms in `wf_lower_function_body_impl` and `wf_lower_expr_complex`. Reuse the
   existing structural masks to find independent statement boundaries, classify several short
   expressions together and emit straight-line operations from validated operand descriptors.
   Keep the ordered path for aliases, side effects, short-circuiting, volatile access and unusual
   type conversions. Measure the percentage of 24.8 million body cycles actually removed, the cost
   of rejected matches, and object equality. A twofold improvement here alone saves about 12 million cycles.
2. **Cut token traffic on ordinary code.** Try a representation that keeps source offsets and a
   macro-candidate mask until expansion or binding requires an identifier. Preserve preprocessor
   order at every definition, include, paste and conditional. Reuse unchanged token spans across
   expansion and structural indexing. Measure retired instructions, fallback frequency and store traffic.
   The frontend needs a comparable redesign even if the body emitter succeeds.
3. **Separate clean builds and repeated edits.** For edit latency, reusing compiled functions with
   validated preprocessor, binding, type-layout, symbol and relocation dependencies could avoid
   most of the work. Report cache hits and invalidations separately from full-compile throughput.

## Intermediate experiments

[All captured development runs](experiments) are separate from the final table. Their short names
identify temporary builds. Only the base and final builds have pinned compiler revisions.

### Choices tested and dropped

- Fusing conversion into lexing on dense decimal runs retired fewer instructions but took
  [9.47 million cycles](experiments/tcheck.fuse.txt) versus
  [7.95 million](experiments/tcheck.decimal.txt) for the separate passes in the development builds.
  The next load depended on finding the previous run's last complete separator.
- Disabling page population on every large input helped [tables](experiments/tables.lazy.txt)
  but slowed [SQLite](experiments/sqlite.lazy.txt). The density hint confines the change.
- Profile-guided splitting trained on shell, Lua and RAD radbin did not reliably improve all
  [SQLite placements](experiments/sqlite.pgsplit.txt). A dispatch table, explicit prefetches,
  packing only the numeric lanes, and the [tile-size sweep](experiments/tt.decimal.txt) also
  failed to show enough additional benefit. The experiment logs are intermediate builds and
  should be used for direction only.

## Checks and reproducibility

All nine `wf_gates` steps passed. The [build](raw/gbuild.zen5.txt), [self-test](raw/gself.zen5.txt)
and [tile gate](raw/gtile.zen5.txt) covered the production drivers and preamble pool.
[Five value fixtures](raw/values.zen5.txt) matched Clang and all 130 tile comparisons passed.
The remaining checks covered [220 c-testsuite programs](raw/gctest.zen5.txt),
[SQLite with two feature sets](raw/gsqlite.zen5.txt), [Lua 5.4.8](raw/glua.zen5.txt),
[musl](raw/gmusl.zen5.txt), [five RAD unity builds and eight execution tests](raw/grad.zen5.txt)
and the [sanitizer sweep](raw/gsan.zen5.txt). The host lacked the
usual Lua test scripts, so the five [included scripts](lua) were used with three link orders.
The initial RAD corpus lacked the standalone `raddbg-assets.c`. I reran the [RAD gate](raw/radfull.zen5.txt)
with that file from the [pinned archive](https://github.com/buster14a/buster-performance/blob/83d7d3311822ffd3487bbf467a8278c89272474f/docs/measurements/tape-rad-9700x-2026-12-01/raddebugger-tape-5b0d5f6.tar.gz)
(SHA-256 `7ac4a66cce29160e6c4ce45a3ede1615bfab33452cb1c322c884011e5d687604`).
[The array check](check_assets.py) compares the four named arrays in the two objects to the source literals,
allowing for differences in section padding. [All 1,262,016 bytes matched](assets-verified.txt).
The timings for those assets use their separate 6,330,352-byte translation unit.

Every single-input pair checked full object equality after each placement. The separate Lua and
musl comparisons hashed all 33 and 1,336 outputs respectively. [Generated boundary cases](raw/edge.zen5.txt)
matched 118,784 bytes of Clang output at five tile sizes. [The hex fixture](raw/hexverify.zen5.txt)
matched all 8,388,608 bytes computed from its generator. It contains no executable functions.
[Extra ASan and UBSan runs](raw/sanextra.zen5.txt) covered the dense fixtures and the two generated sources.

[Injected short writes](raw/short.zen5.txt) in each of the three buffers passed to `writev`
produced the same output as an uninterrupted write. [The wrapper](short_write.c) clips
one request per process. Each test starts with an oversized file to check truncation as well.

I tested the regression fixture against a disposable compiler that counted an entire compacted
run as one element. [The first version of the fixture](raw/mutation.zen5.txt) missed this bug. The final fixture starts
fresh lexing slices near both arrays, and [rejects the faulty compiler](raw/mutant.zen5.txt).
[The final self-test](raw/reself.zen5.txt) and [sanitizer comparison](raw/redense.zen5.txt)
use this version of `tests/wavefront/values/dense.c`. Its hash in the latter log supersedes
the hash of that one test in the original manifest. The compiler did not change.

### Repeating the measurements

Run [the fixture generator](generate.py) in a scratch directory with Python 3 to create
`hex.c`, `edge.c` and `edge_main.c`. The five other synthetic files are reproducible with
[gen_synth.py at 83d7d331](https://github.com/buster14a/buster-performance/blob/83d7d3311822ffd3487bbf467a8278c89272474f/docs/measurements/wavefront-vs-tape-2026-12-12/scripts/gen_synth.py).
I regenerated all five and checked their hashes against the measured files. Run
`python3 gen_synth.py synth` and compare against [the input manifest](raw/envcmd.zen5.txt).
The mixed input contains 912 byte arrays, 881 tables and one function.

The two source roots were `base` and `zen5`. Both used Clang 23.1.4 with
`-O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Isrc`.
The static link used `-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info`.
Each command ran on CPU 2 (performance governor, its SMT sibling CPU 10 offline).
The [recorded commands](commands.txt) include the per-run shared-lock wrapper, flags, input paths,
stage runs and pair ordering. Replace the session owner, link and scratch paths for a new run.

The [load record](load.txt) includes load averages and the busiest processes on entry and
exit for each captured run, with user names omitted. The initial reference driver build
recorded only its entry snapshot because of a relative path in the first version of the
wrapper. This was fixed before collecting the paired timings. Lock wait messages are
omitted from result logs. Setup, waiting and validation occur outside the recorded compiler times.

To verify the patch, run `git diff --binary --full-index 05b17d7e f4fbca72ec81657793da8e592d0b7ad7c6b45787 | sha256sum` in Buster.
The patch SHA-256 is `16b4e1ff76ac2bf461c41d93e2d858c56be7d3ecfd74b077c21ea63972d94f9f`.
